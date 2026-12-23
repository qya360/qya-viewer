#include "render/surfaces.h"

#include <algorithm>

#include "base/geometry.h"
#include "base/scroll_range.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui::render {

void paintVerticalScrollbar(Painter& painter, const Rect& track, float offset, float contentHeight,
                            float viewportHeight)
{
    ScrollRange range;
    range.setViewportHeight(viewportHeight);
    range.setContentHeight(contentHeight);
    range.setOffset(offset);
    if (!range.scrollable() || track.height <= 0.0f) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    const float thumbH = range.thumbHeight(track.height);
    const float thumbY = range.thumbTop(track.height);
    const float thumbW = std::min(track.width, theme::tokens().scrollbarWidth - 4.0f);
    const Rect thumb{ track.x + (track.width - thumbW) * 0.5f, track.y + thumbY, thumbW, thumbH };
    painter.fillRoundRect(thumb, thumbW * 0.5f, t.controlBorderHover);
}

void paintPopupPanel(Painter& painter, const Rect& rect)
{
    if (rect.empty()) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    painter.fillRoundRectGradient(rect, t.radiusLarge, t.pageGlassTop, t.pageGlassBot);
    painter.strokeRoundRect(Rect::fromLTRB(rect.x + 0.5f, rect.y + 0.5f, rect.right() - 0.5f, rect.bottom() - 0.5f),
                            t.radiusLarge, t.controlBorder, 1.0f);
}

void paintBubble(Painter& painter, const Rect& rect)
{
    if (rect.empty()) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    painter.fillRoundRect(rect, t.radiusDefault, t.tooltipBg);
    painter.strokeRoundRect(Rect::fromLTRB(rect.x + 0.5f, rect.y + 0.5f, rect.right() - 0.5f, rect.bottom() - 0.5f),
                            t.radiusDefault, t.tooltipBorder, 1.0f);
}

} // namespace ui::render