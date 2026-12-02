# 配置热重载可行性调研（daemon 侧）

> 范围：只调研 daemon 侧热重载；不涉及 GNOME 扩展、KDE 设置页、Web 配置页改造。只读调研，未修改任何源码。

## 1. 结论

**有条件可行。** 文件变化能复用现有的“会话重建”通道，真正的工作量不在 inotify，而在配置对象的替换边界：ProfileSet/ProfileRuntime 持有对 `Config` 元素的引用、smoother 参数是构造期快照、设备配置按值拷贝。P0（重建式热重载）粗估 2–3 人日（估算，未实测）。

## 2. 现状链路

### 2.1 启动与加载（一次性）

- 入口解析 `-c` 后调用一次 `loadConfig(config_path, config)`（src/smooth_scroll.cpp:136）。
- 除声明（src/config.h:47）与测试（tests/profile_test.cpp:23）外，运行期没有任何重载分支：src/session.cpp:477-495 的 ppoll 主循环里不读配置。

### 2.2 配置数据的持有关系

- `Config` 含 `device_manager` 与 `session.profiles`（src/config.h:41-45）。
- DeviceConfig 按值进入 DeviceManager（src/device_manager.h:87-88；构造 src/device_manager.cpp:376-386），再按值传给 DeviceMonitor（src/device_manager.cpp:623、src/device_manager.h:32-43）；`direct_mode_toggle_key` 复制进 SessionResources（src/device_manager.cpp:627）并成为 Session 的 const 成员（src/session.h:102）。
- `ProfileSet profiles{ config.session }` 在主循环外构造一次（src/smooth_scroll.cpp:166）。`ProfileRuntime` 持有 `const ProfileConfig&`（src/profile.h:12-36），绑定的是 `Config::session::profiles` 的元素；`Session` 又引用持有 ProfileSet（src/session.h:88）。
- 运行期每个鼠标事件读 `activeProfile().config` 的 `wheel_passthrough` 与按钮码（src/session.cpp:297-298、347、365、384）；按键集合用构造期预计算数组（src/profile.h:14-25）。
- smoother 参数是构造期快照：`options_`（src/wheel_smoother.h:275）与派生常量（src/wheel_smoother.cpp:16-66），没有 setter。

### 2.3 会话生命周期与已有的重建通道

- `Session::create` → `initialize` 先等所有物理键释放（src/session.cpp:87）→ EVIOCGRAB（src/session.cpp:116）→ `run` 的 ppoll（src/session.cpp:481-495）。
- 设备拓扑变化时 DeviceMonitor 写 stop_fd（src/device_manager.cpp:372），`run` 返回 RestartRequested（src/session.cpp:526），主循环重新 acquire 并新建 Session，uinput 虚拟设备保留（src/smooth_scroll.cpp:191-193）。
- 即已存在“退出会话—重新枚举设备—新建会话”的路径，热重载可复用；但 ProfileSet 与 DeviceManager 在循环外构造，重建前必须能换成新对象。

## 3. 触发与投递方案对比

| 方案 | 改动面 | 失效风险 | 权限要求 | 生效延迟 | 结论 |
| --- | --- | --- | --- | --- | --- |
| inotify（监听目录） | main 增加 reload eventfd；3 处 poll 集合要加入（src/device_manager.cpp:445、517；src/session.cpp:481） | 只 watch 文件会漏（QSaveFile 用 rename 提交，extensions/kde-setting/src/config_writer.cpp:60-79）；编辑器换 inode；同目录 .bak 复制产生噪音 | 不新增（root 读 /etc） | 毫秒级 + 重建耗时 | 推荐，P0 |
| SIGHUP | 最小：handler + 与 shutdown_fd 同构的唤醒 | 当前没有 handler，SIGHUP 默认处置是终止进程（src/smooth_scroll.cpp:48-76 只装 SIGINT/SIGTERM）；无法判断文件是否写完，需要去抖；没有写入者身份 | root 或同用户可发 | 立即 | P1 手动入口（systemctl reload） |
| 扩展 IPC 请求位 | 结构 32 字节固定，`reserved`（include/smooth_scroll/ipc_protocol.h:22）可放请求位，但要改 3 个前端 | 扩展版本耦合、请求位生命周期与去重 | shm 0666（src/ipc_server.cpp:32-45），任意本地用户可反复触发重建 | 最快 | 否决（本期） |

**被否决的做法及理由**

- 直接对运行态 Config 调用 loadConfig：loadConfig 就地改写传入对象（src/config.cpp:172-217），解析失败只 WARN 继续（src/config.cpp:177-185），会把运行态改成半新半旧。
- 只 watch 配置文件本身：KDE helper 用 QSaveFile 以 rename 提交（extensions/kde-setting/src/config_writer.cpp:74-79），写完后原 inode 消失，watch 失效。
- 扩展 IPC 命令通道：要动三个前端并扩大权限面，收益只是省一次文件事件。

## 4. 生效策略对比

### A. 重建会话（复用 RestartRequested）

全量生效、无引用失效、与现有路径一致。代价：

- 重新 ungrab/grab（src/session.cpp:56-59、116），滚动动量归零（析构中 hardReset，src/session.cpp:56）。
- `initialize` 等所有键释放（src/session.cpp:87）：用户按住 Ctrl/Shift 时重载会被推迟到松手。
- `active_profile_index_` 在 Session 构造时归 0（src/session.h:89），`publishProfileState` 会把 IPC 的 active_profile_id 一并改掉，重建后需要显式恢复。
- ProfileSet 需从循环外（src/smooth_scroll.cpp:166）移到循环内重建；DeviceManager 只持有 shutdown 引用与 fd，可以重建。

### B. 原地热更

前提：profile 数量不变、设备配置不变。

- 只给 `Config::session::profiles` 的现有元素赋值；不要 clear/emplace_back（src/config.cpp:204-205 那种写法会让所有 ProfileRuntime::config 悬空，src/profile.h:13/32）。
- `wheel_passthrough` 与三个按钮码每事件读取，赋值后立即生效（src/session.cpp:297-298、347-384）。
- smoother 数值参数不可原地生效：`options_` 与派生常量是构造期快照（src/wheel_smoother.cpp:16-66），只能重建该 profile 的 WheelSmoother 并 stopMotion，动量丢失。

### 字段级结论

| 配置项 | 热更方式 | 说明 |
| --- | --- | --- |
| smoother.*（模式、速度、阻尼、刹车参数） | B：重建该 profile 的 smoother | 派生常量构造期计算 |
| wheel_passthrough、free_spin/drag_view/auto_scroll 按钮码 | B：同数量下直接赋值 | 每事件读取 |
| keyboard_braking_keys / keyboard_passthrough_keys | A：重建会话 | 决定打开哪些键盘设备（src/device_manager.cpp:409-431）与预计算数组 |
| ignored_devices、direct_mode_toggle_key | A：重建会话 | 按值拷贝并重新枚举（src/device_manager.cpp:483-492） |
| profiles 数量或顺序 | A：重建会话 | 引用与 IPC 索引都会变 |
| device_event_debounce_milliseconds | A，或下次 acquire 生效 | 仅采集期使用（src/device_manager.cpp:441-442） |

## 5. 风险清单

1. 悬空引用（最高危）：ProfileSet 存活期间重分配 `config.session.profiles`，所有 ProfileRuntime::config 悬空（src/profile.h:13/32），滚动时读已释放内存，崩溃或随机行为。触发条件：任何 clear/emplace/push_back 式重载。
2. 坏配置半应用：loadConfig 解析失败只 WARN 后继续（src/config.cpp:177-185），且字段就地改写；直接对运行态调用会让新值旧值混杂，用户看到“改了一半”的手感。
3. 发布版无有效校验：语义校验大量是 assert（src/config.cpp:218-232、src/profile.h:17-25），NDEBUG 下被编译掉，非法组合静默生效。
4. 按键持有导致重建卡住：src/session.cpp:87 等所有键释放；按住修饰键滚动时触发重载，重建推迟到松手。
5. 当前 profile 被重置：Session 构造时 active_profile_index_=0（src/session.h:89），重建后跳回第一个 profile，扩展显示与实际不一致。
6. IPC 索引失配：缩 profile 后越界请求被静默忽略（src/session.cpp:236），扩展仍按旧索引请求，点击无反应。
7. inotify 漏事件：QSaveFile/handler 以 rename 提交（extensions/kde-setting/src/config_writer.cpp:74-79）、vim 换 inode；必须 watch 目录的 IN_CLOSE_WRITE/IN_MOVED_TO/IN_CREATE，并按文件名过滤（.bak 就在同目录，extensions/kde-setting/src/config_writer.cpp:50-57）。
8. 半截文件：truncate+write 型编辑器先产生空文件，解析失败。需要 100–200ms 静默窗口去抖，失败保留旧配置并最多重试一次。
9. 连续触发：一次保存产生多个事件，重建需合并/排队，否则连续 ungrab 造成输入空窗叠加。
10. 权限与攻击面：daemon 以 root 运行（debian/smooth-scroll.service:6-8），配置文件 root 所有；inotify 不新增接口。若改走 IPC 触发，任意本地用户（shm 0666，src/ipc_server.cpp:32-45）可反复触发重建，形成 DoS。
11. 版本漂移：文件头有 `# @config_version: 11`（config/smooth-scroll.toml:4），KDE helper 强制校验（extensions/kde-setting/src/config_helper.cpp:82），daemon 完全忽略，热重载会把过旧/未来 schema 直接吃进来。

## 6. 分阶段实施建议

**P0 重建式热重载（2–3 人日，估算）**

- 把 loadConfig 拆成“解析到临时 Config + 显式校验（release 可用，不依赖 assert）+ 成功才 swap”。
- main 增加 reload eventfd 与 inotify（watch /etc/smooth-scroll 目录），去抖后置 reload_pending；在会话结束/设备重建时重建 ProfileSet 与 DeviceManager。
- 失败路径：WARN、保留旧配置、不重建。
- 验收：改 smoother 参数后下一次滚动即生效；写坏 TOML 时旧配置继续工作；同数量 profile 下当前 profile 保持。

**P1 原地热更与手动触发（1–2 人日，估算）**

- 同数量 profile 时直接字段赋值并重建受影响的 smoother，避免 ungrab。
- 重建后恢复 active_profile_id；补 SIGHUP handler（顺带修掉当前 SIGHUP 会杀进程）与 systemd ExecReload。

**P2 打磨（2–3 人日，估算）**

- 字段级 diff、去抖窗口可配置、文档、`ss reload` CLI。
- 集成测试复用 session-ipc-test 的 libevdev 打桩（CMakeLists.txt:97-110）。

合计 5–8 人日（估算，未实测；不含前端改造）。

**本期明确不做**：IPC 命令通道；运行中修改 ignored_devices 而不重建设备；前端自动感知重载结果。

## 附 A：受影响文件清单

| 文件:行 | 现有职责 | 热重载涉及 |
| --- | --- | --- |
| src/smooth_scroll.cpp:136 | 唯一一次 loadConfig | 改为“临时 Config + 校验 + swap” |
| src/smooth_scroll.cpp:152-166 | 计算 relevant_keyboard_keys、构造 DeviceManager/ProfileSet | 需移入循环以便重建 |
| src/smooth_scroll.cpp:167-200 | acquire/create/run 主循环 | 插入 reload 处理分支 |
| src/config.cpp:172-217 | loadConfig 就地改写、解析失败只 WARN | 需可重入、可失败不改状态 |
| src/config.cpp:218-232 | 仅 debug 生效的交叉校验 | 需 release 校验 |
| src/config.h:41-47 | Config 结构与加载签名 | 可能新增 validateConfig |
| src/session.h:88、102 | ProfileSet 引用、const 触发键 | 重建时机；触发键需可变或重建 |
| src/session.cpp:87、116、477-495 | 等键释放、grab、ppoll 主循环 | reload fd 加入 poll 集合 |
| src/session.cpp:297-298、347-384 | 每事件读 profile 配置 | 原地热更的生效点 |
| src/profile.h:12-36、39-55 | 引用型 ProfileRuntime、ProfileSet | 重建/赋值边界 |
| src/wheel_smoother.cpp:16-66 | 构造期派生常量 | 参数变更只能重建 smoother |
| src/device_manager.cpp:376-386、623、627 | DeviceConfig 拷贝与下传 | 重建 DeviceManager/DeviceMonitor |
| src/device_manager.cpp:372、445、517 | 拓扑变化的 stop_fd 与 poll 点 | 复用为重建信号；加入 reload fd |
| include/smooth_scroll/ipc_protocol.h:13-25、34 | 32 字节固定结构、magic 0x53530003 | 若走 IPC 方案才涉及 |
| src/ipc_server.cpp:32-45 | shm 0666 | IPC 方案的权限风险 |
| debian/smooth-scroll.service:6-8 | root 运行、-c /etc/... | 增加 ExecReload |
| extensions/kde-setting/src/config_writer.cpp:50-79 | .bak + QSaveFile(rename) 提交 | inotify 必须覆盖 rename |
| extensions/kde-setting/src/config_helper.cpp:82 | 强制 @config_version | daemon 侧缺同等校验 |

## 附 B：未验证项

- 重建会话在真实设备上的输入空窗时长：未实测。验证方式：另一终端 `evtest` 观察 ungrab→grab 间隔，重复 20 次取分布。
- inotify 在 QSaveFile、vim、nano 下的实际事件序列：未实测。验证方式：`inotifywait -m /etc/smooth-scroll` 下分别用三种方式保存。
- systemd 的 ExecReload + Type=simple 在目标发行版的行为：未验证。
- 各桌面扩展在 profile 数量变化后是否重建自身索引：未验证（本报告不覆盖前端）。
- 目标发行版 SELinux/AppArmor 是否限制 root 读取 /etc/smooth-scroll：未验证。
