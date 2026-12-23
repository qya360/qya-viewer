#include "base/geometry.h"

#include <algorithm>

namespace ui {

bool Rect::contains(const Point& point) const
{
    return point.x >= x && point.x < right() && point.y >= y && point.y < bottom();
}

Rect Rect::intersected(const Rect& other) const
{
    const float left = std::max(x, other.x);
    const float top = std::max(y, other.y);
    const float r = std::min(right(), other.right());
    const float b = std::min(bottom(), other.bottom());
    if (r <= left || b <= top) {
        return Rect{};
    }
    return Rect::fromLTRB(left, top, r, b);
}

Rect Rect::inset(float dx, float dy) const
{
    return Rect{ x + dx, y + dy, std::max(0.0f, width - dx * 2.0f), std::max(0.0f, height - dy * 2.0f) };
}

Rect Rect::inset(const Padding& padding) const
{
    return Rect{ x + padding.left,
                 y + padding.top,
                 std::max(0.0f, width - padding.left - padding.right),
                 std::max(0.0f, height - padding.top - padding.bottom) };
}

} // namespace ui