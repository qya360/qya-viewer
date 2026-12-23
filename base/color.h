#pragma once

#include <cstdint>

namespace ui {

struct Color {
    // Default is fully transparent so zero-initialized colors never paint black.
    std::uint8_t a = 0;
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    constexpr Color() = default;
    constexpr Color(std::uint8_t alpha, std::uint8_t red, std::uint8_t green, std::uint8_t blue)
        : a(alpha), r(red), g(green), b(blue) {}

    static constexpr Color rgb(std::uint8_t red, std::uint8_t green, std::uint8_t blue)
    {
        return Color(255, red, green, blue);
    }

    static constexpr Color rgba(std::uint8_t red, std::uint8_t green, std::uint8_t blue, std::uint8_t alpha)
    {
        return Color(alpha, red, green, blue);
    }

    constexpr Color withAlpha(std::uint8_t alpha) const { return Color(alpha, r, g, b); }
    constexpr bool transparent() const { return a == 0; }

    constexpr bool operator==(const Color& other) const
    {
        return a == other.a && r == other.r && g == other.g && b == other.b;
    }
    constexpr bool operator!=(const Color& other) const { return !(*this == other); }
};

} // namespace ui