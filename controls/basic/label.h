#pragma once

#include <string>

#include "base/color.h"
#include "base/widget.h"
#include "render/painter.h"

namespace ui {

// Text label. Visual variants (title/body/caption...) are expressed by TextType,
// not by separate widget classes.
class Label : public Widget {
public:
    enum class TextType { Title, Heading, Body, Secondary, Caption };

    explicit Label(std::wstring text = L"", TextType type = TextType::Body);

    void setText(std::wstring text);
    const std::wstring& text() const { return text_; }
    void setTextType(TextType type);
    TextType textType() const { return type_; }
    void setTextAlign(TextAlign align) { align_ = align; invalidate(); }
    TextAlign textAlign() const { return align_; }
    void setEllipsis(bool ellipsis) { ellipsis_ = ellipsis; invalidate(); }
    void setColor(const Color& color);
    void clearColorOverride();
    // Optional per-instance font styling (e.g. large clock digits). 0 / empty keeps TextType defaults.
    void setFontSize(float size);
    void setFontFamily(std::wstring family);
    float fontSize() const;

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    const std::wstring& fontFamily() const;
    Color textColor() const;
    FontWeight fontWeight() const;

    std::wstring text_;
    TextType type_ = TextType::Body;
    TextAlign align_ = TextAlign::Left;
    bool ellipsis_ = true;
    bool hasColor_ = false;
    Color color_;
    float fontSizeOverride_ = 0.0f;
    std::wstring familyOverride_;
};

} // namespace ui