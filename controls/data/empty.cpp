#include "controls/data/empty.h"

#include <algorithm>
#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kGap = 10.0f;
const wchar_t* const kDefaultIcon =
    L"M3 13 L6 5 H18 L21 13 V19 A2 2 0 0 1 19 21 H5 A2 2 0 0 1 3 19 Z M3 13 H9 L10 16 H14 L15 13 H21";
} // namespace

Empty::Empty(std::wstring text) : text_(std::move(text)), icon_(kDefaultIcon)
{
    setHitTransparent(true);
}

void Empty::setText(std::wstring text)
{
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    invalidate();
}

void Empty::setIcon(std::wstring svgPath)
{
    icon_ = std::move(svgPath);
    invalidate();
}

void Empty::setIconSize(float size)
{
    iconSize_ = std::max(8.0f, size);
    invalidate();
}

void Empty::setIconColor(const Color& color)
{
    hasColor_ = true;
    iconColor_ = color;
    invalidate();
}

Size Empty::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float textWidth = 0.0f;
    if (!text_.empty()) {
        textWidth = render::measureText(t.fontFamily, t.fontSizeBase, false, text_).width;
    }
    const float textHeight = text_.empty() ? 0.0f : t.fontSizeBase * 1.4f + kGap;
    return Size{ std::max(iconSize_, textWidth) + padding().left + padding().right,
                 iconSize_ + textHeight + padding().top + padding().bottom };
}

void Empty::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float textHeight = text_.empty() ? 0.0f : t.fontSizeBase * 1.4f + kGap;
    const float total = iconSize_ + textHeight;
    const float top = (height() - total) * 0.5f;
    if (!icon_.empty()) {
        painter.drawIcon(icon_, Rect{ (width() - iconSize_) * 0.5f, top, iconSize_, iconSize_ },
                         hasColor_ ? iconColor_ : t.textTertiary, t.iconStroke);
    }
    if (!text_.empty()) {
        painter.drawText(text_, Rect{ 0.0f, top + iconSize_ + kGap, width(), t.fontSizeBase * 1.4f }, t.textTertiary,
                         t.fontSizeBase, FontWeight::Regular, TextAlign::Center, TextVAlign::Middle, true);
    }
}

} // namespace ui