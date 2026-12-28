#include "controls/basic/button.h"

#include <algorithm>

#include "render/font_cache.h"
#include "render/image.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

Button::Button(std::wstring text, Kind kind) : text_(std::move(text)), kind_(kind)
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void Button::setText(std::wstring text)
{
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    invalidate();
}

void Button::setIcon(const std::wstring& svgPath)
{
    if (icon_ == svgPath) {
        return;
    }
    icon_ = svgPath;
    invalidate();
}

void Button::setImage(std::shared_ptr<const Image> image)
{
    image_ = std::move(image);
    invalidate();
}

void Button::clearImage()
{
    if (!image_) {
        return;
    }
    image_.reset();
    invalidate();
}

void Button::setKind(Kind kind)
{
    if (kind_ == kind) {
        return;
    }
    kind_ = kind;
    invalidate();
}

void Button::setIconOnly(bool iconOnly)
{
    if (iconOnly_ == iconOnly) {
        return;
    }
    iconOnly_ = iconOnly;
    invalidate();
}

void Button::setLayoutMode(LayoutMode mode)
{
    if (layoutMode_ == mode) {
        return;
    }
    layoutMode_ = mode;
    invalidate();
}

void Button::setIconSize(float size)
{
    iconSize_ = size;
    invalidate();
}

void Button::setTextSize(float size)
{
    textSize_ = size;
    invalidate();
}

void Button::setIconGap(float gap)
{
    iconGap_ = gap;
    invalidate();
}

void Button::setSurfaceColors(Color background, Color hover, Color pressed, Color foreground)
{
    customSurface_ = true;
    surfaceBg_ = background;
    surfaceHover_ = hover;
    surfacePressed_ = pressed;
    surfaceFg_ = foreground;
    invalidate();
}

void Button::clearSurfaceColors()
{
    if (!customSurface_) {
        return;
    }
    customSurface_ = false;
    invalidate();
}

void Button::setOnClicked(std::function<void()> callback)
{
    onClicked_ = std::move(callback);
}

Size Button::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    const float iconSide = iconSize_ > 0.0f ? iconSize_ : t.iconSize;
    const float textSize = textSize_ > 0.0f ? textSize_ : t.fontSizeBase;
    const float gap = iconGap_ > 0.0f ? iconGap_ : t.spacingXs + 2.0f;
    const float height = t.controlHeight + padding().top + padding().bottom;
    if (iconOnly_) {
        return Size{ height, height };
    }
    float textWidth = 0.0f;
    float textHeight = 0.0f;
    if (!text_.empty()) {
        const bool bold = textBold_ || kind_ != Kind::Ghost;
        const Size measured =
            render::measureTextStyled(t.fontFamily, textSize, bold, textItalic_, textUnderline_, textStrike_, text_);
        textWidth = measured.width;
        textHeight = measured.height > 0.0f ? measured.height : textSize * 1.35f;
    }
    if (layoutMode_ == LayoutMode::Vertical) {
        const bool hasIcon = image_ != nullptr || !icon_.empty();
        const bool hasText = !text_.empty();
        const float contentWidth = std::max(hasIcon ? iconSide : 0.0f, hasText ? textWidth : 0.0f);
        float contentHeight = (hasIcon ? iconSide : 0.0f) + (hasText ? textHeight : 0.0f);
        if (hasIcon && hasText) {
            contentHeight += gap;
        }
        return Size{ contentWidth + t.controlPaddingX * 2.0f + padding().left + padding().right,
                     std::max(height, contentHeight + 8.0f) };
    }
    float contentWidth = textWidth;
    if (image_ != nullptr || !icon_.empty()) {
        contentWidth += iconSide;
        if (!text_.empty()) {
            contentWidth += gap;
        }
    }
    return Size{ contentWidth + t.controlPaddingX * 2.0f + padding().left + padding().right, height };
}

void Button::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void Button::onMouseLeave()
{
    hover_ = false;
    pressed_ = false;
    invalidate();
}

void Button::onMouseDown(Event& event)
{
    if (!enabled()) {
        return;
    }
    pressed_ = true;
    event.handled = true;
    invalidate();
}

void Button::onMouseUp(Event& event)
{
    if (pressed_) {
        pressed_ = false;
        invalidate();
    }
    event.handled = true;
}

void Button::onClick(Event& event)
{
    event.handled = true;
    activate();
}

void Button::onKeyDown(Event& event)
{
    if (event.key == Key::Enter || event.key == Key::Space) {
        event.handled = true;
        activate();
    }
}

void Button::activate()
{
    if (!enabled()) {
        return;
    }
    if (onClicked_) {
        onClicked_();
    }
}

void Button::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const float iconSide = iconSize_ > 0.0f ? iconSize_ : t.iconSize;
    const float textSize = textSize_ > 0.0f ? textSize_ : t.fontSizeBase;
    const float gap = iconGap_ > 0.0f ? iconGap_ : t.spacingXs + 2.0f;
    const bool vertical = layoutMode_ == LayoutMode::Vertical && !iconOnly_;
    Rect surface = rect;
    if (vertical) {
        surface = rect.inset(2.0f, 2.0f);
    } else if (iconOnly_ && kind_ == Kind::Ghost) {
        const float side = std::min(iconSide + 12.0f, std::min(width(), height()));
        surface = Rect{ (width() - side) * 0.5f, (height() - side) * 0.5f, side, side };
    }
    const float surfaceRadius = vertical ? t.radiusDefault : t.radiusDefault;

    Color background;
    Color border;
    Color foreground;
    const bool active = enabled();
    if (!active) {
        background = kind_ == Kind::Primary || kind_ == Kind::Danger ? t.accent.withAlpha(70) : t.controlDisabledBg;
        border = kind_ == Kind::Default ? t.controlBorder.withAlpha(18) : Color();
        foreground = t.textDisabled;
    } else if (customSurface_) {
        background = pressed_ ? surfacePressed_ : (hover_ ? surfaceHover_ : surfaceBg_);
        foreground = surfaceFg_;
    } else {
        switch (kind_) {
        case Kind::Primary:
            background = pressed_ ? t.accentPressed : (hover_ ? t.accentHover : t.accent);
            foreground = t.textOnAccent;
            break;
        case Kind::Danger:
            background = pressed_ ? t.danger.withAlpha(220) : (hover_ ? t.dangerHover : t.danger);
            foreground = t.textOnAccent;
            break;
        case Kind::Ghost:
            background = underlineOnHover_ ? Color()
                                           : (pressed_ ? t.controlBgPressed : (hover_ ? t.itemHoverBg : Color()));
            foreground = hover_ ? t.textOnAccent : t.textPrimary;
            break;
        case Kind::Default:
        default:
            background = pressed_ ? t.controlBgPressed : (hover_ ? t.controlBgHover : t.controlBg);
            border = hover_ ? t.controlBorderHover : t.controlBorder;
            foreground = t.textPrimary;
            break;
        }
    }

    if (!background.transparent()) {
        painter.fillRoundRect(surface, surfaceRadius, background);
    }
    if (!border.transparent()) {
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), surfaceRadius, border, 1.0f);
    }
    if (focusVisible()) {
        painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), surfaceRadius,
                                t.focusRing, 1.5f);
    }

    const bool showText = !iconOnly_ && !text_.empty();
    const bool hasImage = image_ != nullptr;
    const bool showIcon = hasImage || !icon_.empty();
    const bool measureBold = textBold_ || kind_ != Kind::Ghost;
    const Size textMeasured =
        showText ? render::measureTextStyled(t.fontFamily, textSize, measureBold, textItalic_, textUnderline_,
                                             textStrike_, text_)
                 : Size{};
    const float textW = showText ? textMeasured.width : 0.0f;
    const float textH = showText ? textSize * 1.35f : 0.0f;
    const FontWeight textWeight = textBold_ ? FontWeight::Bold : (kind_ == Kind::Ghost ? FontWeight::Regular : FontWeight::Medium);
    auto drawGlyph = [&painter, this, &foreground, &t, iconSide](const Rect& rect) {
        if (image_ != nullptr) {
            painter.drawImage(image_, rect);
        } else {
            painter.drawIcon(icon_, rect, foreground, t.iconStroke);
        }
    };

    if (vertical) {
        const float contentH = (showIcon ? iconSide : 0.0f) + (showText ? textH : 0.0f) +
                               (showIcon && showText ? gap : 0.0f);
        float y = (height() - contentH) * 0.5f;
        if (showIcon) {
            drawGlyph(Rect{ (width() - iconSide) * 0.5f, y, iconSide, iconSide });
            y += iconSide + (showText ? gap : 0.0f);
        }
        if (showText) {
            painter.drawTextStyled(text_, Rect{ 0.0f, y, width(), textH }, foreground, textSize, textWeight,
                                   textItalic_, textUnderline_, textStrike_, TextAlign::Center, TextVAlign::Middle,
                                   true);
        }
        return;
    }

    const float totalW = (showIcon ? iconSide : 0.0f) + (showIcon && showText ? gap : 0.0f) + textW;
    float cursorX = (width() - totalW) * 0.5f;
    float iconLeftX = cursorX;
    if (showIcon) {
        drawGlyph(Rect{ cursorX, (height() - iconSide) * 0.5f, iconSide, iconSide });
        iconLeftX = cursorX;
        cursorX += iconSide + (showText ? gap : 0.0f);
    }
    if (showText) {
        painter.drawTextStyled(text_, Rect{ cursorX, 0.0f, textW + 2.0f, height() }, foreground, textSize, textWeight,
                               textItalic_, textUnderline_, textStrike_, TextAlign::Left, TextVAlign::Middle, false);
        if (hover_ && underlineOnHover_ && active) {
            const float startX = showIcon ? iconLeftX : cursorX;
            const float y = height() * 0.5f + textH * 0.5f;
            painter.strokeLine(Point{ startX, y }, Point{ cursorX + textW, y }, t.textSecondary, 1.5f);
        }
    }
}

} // namespace ui