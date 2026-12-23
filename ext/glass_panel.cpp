#include "ext/glass_panel.h"

#include <algorithm>
#include <utility>

#include "render/painter.h"

namespace ui {

GlassPanel::GlassPanel()
{
    setHitTransparent(true);
}

void GlassPanel::setTitle(std::wstring title)
{
    title_ = std::move(title);
    invalidate();
}

void GlassPanel::setCollapsed(bool collapsed)
{
    if (collapsed_ == collapsed) {
        return;
    }
    collapsed_ = collapsed;
    invalidate();
}

void GlassPanel::setLocked(bool locked)
{
    if (locked_ == locked) {
        return;
    }
    locked_ = locked;
    invalidate();
}

Size GlassPanel::preferredSize() const
{
    return Size{ 252.0f, 252.0f };
}

void GlassPanel::paintSelf(Painter& painter)
{
    const float w = width();
    const float h = height();
    if (w <= 0.0f || h <= 0.0f) {
        return;
    }
    const Rect r{ 0.0f, 0.0f, w, h };
    painter.fillRoundRectGradient(r, cornerRadius_, Color::rgba(26, 60, 108, collapsed_ ? 195 : 150),
                                  Color::rgba(14, 34, 66, collapsed_ ? 175 : 108));
    painter.strokeRoundRect(Rect{ 0.5f, 0.5f, std::max(0.0f, w - 1.0f), std::max(0.0f, h - 1.0f) }, cornerRadius_,
                            Color::rgba(150, 200, 255, collapsed_ ? 85 : 70), 1.0f);
    if (!collapsed_) {
        painter.strokeLine(Point{ 10.0f, headerHeight_ }, Point{ w - 10.0f, headerHeight_ },
                           Color::rgba(140, 190, 255, 45), 1.0f);
    }
    std::wstring text = title_;
    if (locked_) {
        text += L"  · 已锁定";
    }
    const float titleWidth = std::max(24.0f, w - 96.0f);
    painter.drawText(text, Rect{ 12.0f, 0.0f, titleWidth, headerHeight_ }, Color::rgba(238, 246, 255, 248), 12.5f,
                     FontWeight::SemiBold, TextAlign::Left, TextVAlign::Middle, true);
    if (!collapsed_ && !locked_) {
        // Resize grip at the bottom-right corner: three short diagonal strokes.
        const float x1 = w - 6.0f;
        const float y1 = h - 6.0f;
        const Color gripColor = Color::rgba(190, 220, 255, 130);
        for (int i = 0; i < 3; ++i) {
            const float offset = static_cast<float>(i) * 4.0f;
            painter.strokeLine(Point{ x1 - 5.0f - offset, y1 }, Point{ x1, y1 - 5.0f - offset }, gripColor, 1.2f);
        }
    }
}

} // namespace ui