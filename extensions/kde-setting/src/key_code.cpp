// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Wayne6530

#include "key_code.h"

#include <QKeyEvent>

namespace SmoothScrollSettings
{
namespace
{

// X11 key codes start at 9 for the first evdev key, i.e. they are the evdev
// code plus 8. This is the fixed offset between the two numbering schemes in
// XKB; see the "keycodes" section of the xkbcommon documentation.
constexpr int X11KeyCodeOffset = 8;

}  // namespace

int evdevKeyCodeFromScanCode(int scanCode)
{
  // Qt reports the X11/XKB key code on every Linux platform plugin, including
  // Wayland, so the offset is removed unconditionally.
  const int code = scanCode - X11KeyCodeOffset;
  // KEY_RESERVED is 0. X11 key codes are 8-bit, so the KCM only binds keys
  // whose evdev code fits in one byte.
  return code > 0 && code <= 255 ? code : 0;
}

int evdevKeyCodeForQtKey(int qtKey)
{
  switch (qtKey)
  {
  case Qt::Key_Escape:
    return 1;
  case Qt::Key_Backspace:
    return 14;
  case Qt::Key_Tab:
    return 15;
  case Qt::Key_Return:
  case Qt::Key_Enter:
    return 28;
  case Qt::Key_Control:
    return 29;
  case Qt::Key_Shift:
    return 42;
  case Qt::Key_Alt:
    return 56;
  case Qt::Key_Space:
    return 57;
  case Qt::Key_CapsLock:
    return 58;
  case Qt::Key_F1:
    return 59;
  case Qt::Key_F2:
    return 60;
  case Qt::Key_F3:
    return 61;
  case Qt::Key_F4:
    return 62;
  case Qt::Key_F5:
    return 63;
  case Qt::Key_F6:
    return 64;
  case Qt::Key_F7:
    return 65;
  case Qt::Key_F8:
    return 66;
  case Qt::Key_F9:
    return 67;
  case Qt::Key_F10:
    return 68;
  case Qt::Key_NumLock:
    return 69;
  case Qt::Key_ScrollLock:
    return 70;
  case Qt::Key_F11:
    return 87;
  case Qt::Key_F12:
    return 88;
  case Qt::Key_Home:
    return 102;
  case Qt::Key_Up:
    return 103;
  case Qt::Key_PageUp:
    return 104;
  case Qt::Key_Left:
    return 105;
  case Qt::Key_Right:
    return 106;
  case Qt::Key_End:
    return 107;
  case Qt::Key_Down:
    return 108;
  case Qt::Key_PageDown:
    return 109;
  case Qt::Key_Insert:
    return 110;
  case Qt::Key_Delete:
    return 111;
  case Qt::Key_VolumeMute:
    return 113;
  case Qt::Key_VolumeDown:
    return 114;
  case Qt::Key_VolumeUp:
    return 115;
  case Qt::Key_Meta:
  case Qt::Key_Super_L:
    return 125;
  case Qt::Key_Super_R:
    return 126;
  case Qt::Key_Print:
    return 99;
  case Qt::Key_Pause:
    return 119;
  case Qt::Key_Menu:
    return 139;
  case Qt::Key_F13:
    return 183;
  case Qt::Key_F14:
    return 184;
  case Qt::Key_F15:
    return 185;
  case Qt::Key_F16:
    return 186;
  case Qt::Key_F17:
    return 187;
  case Qt::Key_F18:
    return 188;
  case Qt::Key_F19:
    return 189;
  case Qt::Key_F20:
    return 190;
  case Qt::Key_F21:
    return 191;
  case Qt::Key_F22:
    return 192;
  case Qt::Key_F23:
    return 193;
  case Qt::Key_F24:
    return 194;
  default:
    return 0;
  }
}

int evdevKeyCodeForEvent(const QKeyEvent& event)
{
  const int fromScanCode = evdevKeyCodeFromScanCode(static_cast<int>(event.nativeScanCode()));
  if (fromScanCode > 0)
    return fromScanCode;
  return evdevKeyCodeForQtKey(event.key());
}

}  // namespace SmoothScrollSettings
