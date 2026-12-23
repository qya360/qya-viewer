#include "controls/basic/label.h"

#include "render/font_cache.h"
#include "theme/tokens.h"

namespace ui {

Label::Label(std::wstring text, TextType type) : text_(std::move(text)), type_(type)
{
}

void Label::setText(std::wstring text)
{
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    invalidate();
}

void Label::setTextType(TextType type)
{
    if (type_ == type) {
        return;
    }
    type_ = type;
    invalidate();
}

void Label::setColor(const Color& color)
{
    hasColor_ = true;
    color_ = color;
    invalidate();
}

void Label::clearColorOverride()
{
    hasColor_ = false;
    invalidate();
}

void Label::setFontSize(float size)
{
    if (fontSizeOverride_ == size) {
        return;
    }
    fontSizeOverride_ = size;
    invalidate();
}

void Label::setFontFamily(std::wstring family)
{
    if (familyOverride_ == family) {
        return;
    }
    familyOverride_ = std::move(family);
    invalidate();
}

const std::wstring& Label::fontFamily() const
{
    return familyOverride_.empty() ? theme::tokens().fontFamily : familyOverride_;
}

float Label::fontSize() const
{
    if (fontSizeOverride_ > 0.0f) {
        return fontSizeOverride_;
    }
    const theme::Tokens& t = theme::tokens();
    switch (type_) {
    case TextType::Title:
        return t.fontSizeTitle;
    case TextType::Heading:
        return t.fontSizeMedium;
    case TextType::Caption:
        return t.fontSizeSmall;
    case TextType::Body:
    case TextType::Secondary:
    default:
        return t.fontSizeBase;
    }
}

Color Label::textColor() const
{
    if (hasColor_) {
        return color_;
    }
    const theme::Tokens& t = theme::tokens();
    switch (type_) {
    case TextType::Secondary:
        return t.textSecondary;
    case TextType::Caption:
        return t.textTertiary;
    default:
        return t.textPrimary;
    }
}

FontWeight Label::fontWeight() const
{
    switch (type_) {
    case TextType::Title:
        return FontWeight::SemiBold;
    case TextType::Heading:
        return FontWeight::Medium;
    default:
        return FontWeight::Regular;
    }
}

Size Label::preferredSize() const
{
    const bool bold = fontSizeOverride_ <= 0.0f && fontWeight() != FontWeight::Regular;
    const Size measured = render::measureText(fontFamily(), fontSize(), bold, text_);
    const float lineHeight = measured.height > 0.0f ? measured.height : fontSize() * 1.35f;
    return Size{ measured.width + padding().left + padding().right, lineHeight + padding().top + padding().bottom };
}

void Label::paintSelf(Painter& painter)
{
    if (text_.empty()) {
        return;
    }
    const Rect area = Rect{ 0.0f, 0.0f, width(), height() }.inset(padding());
    painter.drawText(text_, area, textColor(), fontSize(), fontSizeOverride_ > 0.0f ? FontWeight::Regular : fontWeight(),
                     align_, TextVAlign::Middle, ellipsis_, fontFamily());
}

} // namespace ui