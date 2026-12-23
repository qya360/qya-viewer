#include "controls/other/divider.h"

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

Divider::Divider(Orientation orientation) : orientation_(orientation)
{
    setHitTransparent(true);
}

Size Divider::preferredSize() const
{
    if (orientation_ == Orientation::Horizontal) {
        return Size{ 0.0f, 1.0f };
    }
    return Size{ 1.0f, 0.0f };
}

void Divider::paintSelf(Painter& painter)
{
    const Color color = theme::tokens().divider;
    if (orientation_ == Orientation::Horizontal) {
        const float y = height() * 0.5f;
        painter.strokeLine(Point{ 0.0f, y }, Point{ width(), y }, color, 1.0f);
    } else {
        const float x = width() * 0.5f;
        painter.strokeLine(Point{ x, 0.0f }, Point{ x, height() }, color, 1.0f);
    }
}

} // namespace ui