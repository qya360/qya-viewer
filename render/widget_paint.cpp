#include "base/widget.h"

#include <utility>

#include "render/painter.h"

namespace ui {

void Widget::paint(Painter& painter)
{
    if (!visible_) {
        return;
    }
    paintSelf(painter);
    if (children_.empty()) {
        return;
    }
    const bool clipped = clipChildren() && bounds_.width > 0.0f && bounds_.height > 0.0f;
    if (clipped) {
        painter.save();
        painter.clipRect(Rect{ 0.0f, 0.0f, bounds_.width, bounds_.height });
    }
    for (auto& child : children_) {
        if (!child->visible_) {
            continue;
        }
        painter.save();
        painter.translate(child->bounds_.x, child->bounds_.y);
        child->paint(painter);
        painter.restore();
    }
    if (clipped) {
        painter.restore();
    }
    paintOverlay(painter);
}

} // namespace ui