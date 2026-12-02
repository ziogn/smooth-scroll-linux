// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Wayne6530

#pragma once

class QKeyEvent;

namespace SmoothScrollSettings
{

// The configuration stores Linux evdev KEY_* codes, but QKeyEvent reports the
// platform scan code. Every Linux platform plugin of Qt 6 (xcb, Wayland and
// evdev/eglfs) reports the X11/XKB key code, which is the evdev code plus a
// fixed offset, so the offset is always removed.
//
// QKeyEvent::nativeVirtualKey() is not usable here: on Wayland it is the
// keysym, not an evdev code.

// Converts a QKeyEvent::nativeScanCode() value to an evdev KEY_* code, or 0
// when the value cannot be a key code.
int evdevKeyCodeFromScanCode(int scanCode);

// Fallback for events that carry no usable scan code (synthetic events, some
// platforms). Only keys whose evdev code is the same on every standard layout
// are mapped here; layout dependent keys return 0.
int evdevKeyCodeForQtKey(int qtKey);

int evdevKeyCodeForEvent(const QKeyEvent& event);

}  // namespace SmoothScrollSettings
