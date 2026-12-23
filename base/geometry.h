#pragma once

namespace ui {

struct Point {
    float x = 0.0f;
    float y = 0.0f;
};

struct Size {
    float width = 0.0f;
    float height = 0.0f;
};

struct Padding {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;

    constexpr Padding() = default;
    constexpr Padding(float all) : left(all), top(all), right(all), bottom(all) {}
    constexpr Padding(float l, float t, float r, float b) : left(l), top(t), right(r), bottom(b) {}
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;

    constexpr float right() const { return x + width; }
    constexpr float bottom() const { return y + height; }
    constexpr bool empty() const { return width <= 0.0f || height <= 0.0f; }

    bool contains(const Point& point) const;
    Rect intersected(const Rect& other) const;
    Rect inset(float dx, float dy) const;
    Rect inset(const Padding& padding) const;

    static constexpr Rect fromLTRB(float left, float top, float right, float bottom)
    {
        return Rect{ left, top, right - left, bottom - top };
    }
};

} // namespace ui