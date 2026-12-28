#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/widget.h"
#include "controls/form/text_area.h"

namespace ui {

class Button;
class ContextMenu;

// Compact rich-text editor composite: formatting toolbar (B/I/U/S + image) and
// a multi-line TextArea with live format-state sync. Products embed this one
// control instead of laying out format buttons themselves.
class RichTextEditor : public Widget {
public:
    enum class LinePrefix { Bullet, Ordered, Checklist, Quote };

    explicit RichTextEditor(std::wstring text = L"");
    ~RichTextEditor() override = default;

    TextArea* body() const { return body_; }

    void setText(std::wstring text);
    const std::wstring& text() const;
    void setFormats(std::vector<TextRunFormat> formats);
    const std::vector<TextRunFormat>& formats() const;
    void setPlaceholder(std::wstring placeholder);
    void setReadOnly(bool readOnly);

    bool toggleFormat(unsigned flag);
    void toggleLinePrefix(LinePrefix kind);
    void applyFontSize(float size);
    void applyColor(unsigned rgb);
    void refreshFormatState();
    void setEditingEnabled(bool enabled);
    void setOnChanged(std::function<void(const std::wstring&)> callback);
    void setOnImageRequested(std::function<void()> callback);
    // Optional note-color tint for the whole composite (toolbar + body share one surface).
    void setSurfaceTint(Color background, Color border);
    void clearSurfaceTint();

    void arrange();
    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;
    bool clipChildren() const override { return true; }

private:
    void applyButtonState(Button* button, unsigned flag);

    TextArea* body_ = nullptr;
    Button* boldButton_ = nullptr;
    Button* italicButton_ = nullptr;
    Button* underlineButton_ = nullptr;
    Button* strikeButton_ = nullptr;
    Button* bulletButton_ = nullptr;
    Button* orderedButton_ = nullptr;
    Button* checklistButton_ = nullptr;
    Button* quoteButton_ = nullptr;
    Button* sizeButton_ = nullptr;
    Button* colorButton_ = nullptr;
    Button* imageButton_ = nullptr;
    ContextMenu* sizeMenu_ = nullptr;
    ContextMenu* colorMenu_ = nullptr;
    bool hasSurfaceTint_ = false;
    Color tintBg_;
    Color tintBorder_;
    std::function<void()> onImageRequested_;
};

} // namespace ui