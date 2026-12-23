#include "controls/basic/icon.h"

#include <algorithm>

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

Icon::Icon(std::wstring svgPath, Color color) : path_(std::move(svgPath)), color_(color)
{
    customColor_ = color.a != 0;
}

void Icon::setPath(std::wstring svgPath)
{
    if (path_ == svgPath) {
        return;
    }
    path_ = std::move(svgPath);
    invalidate();
}

void Icon::setColor(const Color& color)
{
    customColor_ = true;
    color_ = color;
    invalidate();
}

void Icon::setStrokeWidth(float strokeWidth)
{
    strokeWidth_ = strokeWidth;
    invalidate();
}

Size Icon::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    return Size{ t.iconSize + padding().left + padding().right, t.iconSize + padding().top + padding().bottom };
}

void Icon::paintSelf(Painter& painter)
{
    if (path_.empty()) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    const Rect area = Rect{ 0.0f, 0.0f, width(), height() }.inset(padding());
    const float side = std::min(area.width, area.height);
    const Rect target{ area.x + (area.width - side) * 0.5f, area.y + (area.height - side) * 0.5f, side, side };
    const Color tint = customColor_ ? color_ : t.textPrimary;
    painter.drawIcon(path_, target, tint, strokeWidth_ > 0.0f ? strokeWidth_ : t.iconStroke);
}

} // namespace ui