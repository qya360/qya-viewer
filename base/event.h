#pragma once

namespace ui {

enum class EventType {
    MouseEnter,
    MouseLeave,
    MouseMove,
    MouseDown,
    MouseUp,
    Click,
    DoubleClick,
    Wheel,
    KeyDown,
    KeyChar,
    FocusIn,
    FocusOut
};

enum class MouseButton { Left, Right, Middle };

enum class CursorShape { Arrow, Hand, IBeam, SizeAll, Crosshair, BigCrosshair, SizeNWSE, SizeNESW, SizeNS, SizeWE, Hidden };

// Virtual-key constants mirroring the platform values, so controls and base routing
// stay independent of platform headers.
namespace Key {
constexpr unsigned Backspace = 0x08;
constexpr unsigned Tab = 0x09;
constexpr unsigned Enter = 0x0D;
constexpr unsigned Escape = 0x1B;
constexpr unsigned Space = 0x20;
constexpr unsigned End = 0x23;
constexpr unsigned Home = 0x24;
constexpr unsigned Left = 0x25;
constexpr unsigned Up = 0x26;
constexpr unsigned Right = 0x27;
constexpr unsigned Down = 0x28;
constexpr unsigned Delete = 0x2E;
constexpr unsigned A = 0x41;
constexpr unsigned B = 0x42;
constexpr unsigned C = 0x43;
constexpr unsigned D = 0x44;
constexpr unsigned E = 0x45;
constexpr unsigned H = 0x48;
constexpr unsigned L = 0x4C;
constexpr unsigned M = 0x4D;
constexpr unsigned N = 0x4E;
constexpr unsigned O = 0x4F;
constexpr unsigned P = 0x50;
constexpr unsigned R = 0x52;
constexpr unsigned S = 0x53;
constexpr unsigned T = 0x54;
constexpr unsigned F = 0x46;
constexpr unsigned V = 0x56;
constexpr unsigned X = 0x58;
constexpr unsigned Y = 0x59;
constexpr unsigned Z = 0x5A;
} // namespace Key

struct Event {
    EventType type = EventType::MouseMove;
    float x = 0.0f; // coordinates relative to the receiving widget
    float y = 0.0f;
    MouseButton button = MouseButton::Left;
    int wheelDelta = 0;
    unsigned key = 0;
    wchar_t ch = 0;
    bool ctrl = false;
    bool shift = false;
    bool alt = false;
    bool handled = false;
};

} // namespace ui