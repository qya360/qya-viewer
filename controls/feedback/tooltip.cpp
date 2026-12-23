#include "controls/feedback/tooltip.h"

#include <algorithm>
#include <vector>

#include "render/font_cache.h"
#include "render/painter.h"
#include "render/surfaces.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kPadX = 10.0f;
constexpr float kPadY = 6.0f;

std::vector<std::wstring> wrapLines(const std::wstring& text, const theme::Tokens& t, float maxTextWidth,
                                    float& measuredWidth, float& lineHeight)
{
    std::vector<std::wstring> lines;
    const Size full = render::measureText(t.fontFamily, t.fontSizeSmall, false, text);
    measuredWidth = full.width;
    lineHeight = full.height > 0.0f ? full.height : t.fontSizeSmall * 1.35f;
    if (text.empty() || maxTextWidth <= 0.0f || full.width <= maxTextWidth) {
        if (!text.empty()) {
            lines.push_back(text);
        }
        return lines;
    }
    std::wstring current;
    float widest = 0.0f;
    for (wchar_t ch : text) {
        if (ch == L'\r') {
            continue;
        }
        if (ch == L'\n') {
            const Size lineSize = render::measureText(t.fontFamily, t.fontSizeSmall, false, current);
            widest = std::max(widest, lineSize.width);
            lines.push_back(current);
            current.clear();
            continue;
        }
        std::wstring candidate = current;
        candidate.push_back(ch);
        const Size candidateSize = render::measureText(t.fontFamily, t.fontSizeSmall, false, candidate);
        if (!current.empty() && candidateSize.width > maxTextWidth) {
            const Size lineSize = render::measureText(t.fontFamily, t.fontSizeSmall, false, current);
            widest = std::max(widest, lineSize.width);
            lines.push_back(current);
            current.assign(1, ch);
        } else {
            current = std::move(candidate);
        }
    }
    if (!current.empty()) {
        const Size lineSize = render::measureText(t.fontFamily, t.fontSizeSmall, false, current);
        widest = std::max(widest, lineSize.width);
        lines.push_back(current);
    }
    measuredWidth = widest;
    return lines;
}
} // namespace

Tooltip::Tooltip(std::wstring text) : text_(std::move(text))
{
    setHitTransparent(true);
}

void Tooltip::setText(std::wstring text)
{
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    invalidate();
}

void Tooltip::setMaxWidth(float maxWidth)
{
    const float clamped = std::max(0.0f, maxWidth);
    if (maxWidth_ == clamped) {
        return;
    }
    maxWidth_ = clamped;
    invalidate();
}

Size Tooltip::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float measuredWidth = 0.0f;
    float lineHeight = 0.0f;
    const float maxTextWidth = maxWidth_ > 0.0f ? std::max(20.0f, maxWidth_ - kPadX * 2.0f) : 0.0f;
    const std::vector<std::wstring> lines = wrapLines(text_, t, maxTextWidth, measuredWidth, lineHeight);
    const float linesCount = static_cast<float>(std::max<std::size_t>(1, lines.size()));
    const float contentWidth = measuredWidth + kPadX * 2.0f;
    const float width = maxWidth_ > 0.0f ? std::min(maxWidth_, std::max(20.0f, contentWidth)) : contentWidth;
    return Size{ width, linesCount * lineHeight + kPadY * 2.0f };
}

void Tooltip::paintSelf(Painter& painter)
{
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    render::paintBubble(painter, rect);
    if (text_.empty()) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    float measuredWidth = 0.0f;
    float lineHeight = 0.0f;
    const float maxTextWidth = maxWidth_ > 0.0f ? std::max(20.0f, maxWidth_ - kPadX * 2.0f) : 0.0f;
    const std::vector<std::wstring> lines = wrapLines(text_, t, maxTextWidth, measuredWidth, lineHeight);
    float y = kPadY;
    for (const std::wstring& line : lines) {
        const Rect lineRect{ kPadX, y, std::max(0.0f, width() - kPadX * 2.0f), lineHeight };
        painter.drawText(line, lineRect, t.textPrimary, t.fontSizeSmall, FontWeight::Regular, TextAlign::Left,
                         TextVAlign::Middle, false);
        y += lineHeight;
    }
}

} // namespace ui