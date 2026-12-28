#pragma once

#include <functional>
#include <memory>
#include <string>

#include "base/color.h"
#include "base/widget.h"

namespace ui {

class Image;

// One button implementation for every visual form: text-only, icon-only and icon+text.
// IconButton reuses this same state machine instead of duplicating button logic.
class Button : public Widget {
public:
    enum class Kind { Default, Primary, Ghost, Danger };
    enum class LayoutMode { Horizontal, Vertical };

    explicit Button(std::wstring text = L"", Kind kind = Kind::Default);

    void setText(std::wstring text);
    const std::wstring& text() const { return text_; }
    void setIcon(const std::wstring& svgPath);
    const std::wstring& icon() const { return icon_; }
    // Optional bitmap icon (e.g. a real file-type icon); takes precedence over the SVG icon.
    void setImage(std::shared_ptr<const Image> image);
    void clearImage();
    void setKind(Kind kind);
    Kind kind() const { return kind_; }
    void setIconOnly(bool iconOnly);
    bool iconOnly() const { return iconOnly_; }
    void setLayoutMode(LayoutMode mode);
    LayoutMode layoutMode() const { return layoutMode_; }
    // 0 keeps the token default.
    void setIconSize(float size);
    void setTextSize(float size);
    // Inline text-style flags (rich-text toolbar B/I/U/S glyphs and similar).
    void setTextBold(bool bold) { textBold_ = bold; invalidate(); }
    void setTextItalic(bool italic) { textItalic_ = italic; invalidate(); }
    void setTextUnderline(bool underline) { textUnderline_ = underline; invalidate(); }
    void setTextStrike(bool strike) { textStrike_ = strike; invalidate(); }
    void setIconGap(float gap);
    void setUnderlineOnHover(bool underline) { underlineOnHover_ = underline; }
    // Optional custom surface colors for data-driven buttons (overrides the Kind palette).
    void setSurfaceColors(Color background, Color hover, Color pressed, Color foreground);
    void clearSurfaceColors();
    void setOnClicked(std::function<void()> callback);

    Size preferredSize() const override;

    void onMouseEnter() override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onMouseUp(Event& event) override;
    void onClick(Event& event) override;
    void onKeyDown(Event& event) override;

protected:
    void paintSelf(Painter& painter) override;
    void activate();

private:
    std::wstring text_;
    std::wstring icon_;
    std::shared_ptr<const Image> image_;
    Kind kind_ = Kind::Default;
    LayoutMode layoutMode_ = LayoutMode::Horizontal;
    bool iconOnly_ = false;
    float iconSize_ = 0.0f;
    float textSize_ = 0.0f;
    float iconGap_ = 0.0f;
    bool underlineOnHover_ = false;
    bool textBold_ = false;
    bool textItalic_ = false;
    bool textUnderline_ = false;
    bool textStrike_ = false;
    bool customSurface_ = false;
    Color surfaceBg_;
    Color surfaceHover_;
    Color surfacePressed_;
    Color surfaceFg_;
    bool hover_ = false;
    bool pressed_ = false;
    std::function<void()> onClicked_;
};

} // namespace ui