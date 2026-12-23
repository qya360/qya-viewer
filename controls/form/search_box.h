#pragma once

#include <functional>
#include <string>

#include "base/widget.h"

namespace ui {

class Input;
class IconButton;

// Search input composite: leading search icon, frameless Input and a clear button that
// appears while there is text. Wraps the frame so it reads as one control.
class SearchBox : public Widget {
public:
    explicit SearchBox(std::wstring placeholder = L"");
    ~SearchBox() override;

    void setText(std::wstring text);
    const std::wstring& text() const;
    void setPlaceholder(std::wstring placeholder);
    void setOnChanged(std::function<void(const std::wstring&)> callback);
    void setOnSearch(std::function<void(const std::wstring&)> callback);
    void setOnFocusChanged(std::function<void(bool)> callback);
    bool inputFocused() const;
    void focusInput();

    Size preferredSize() const override;

    void onMouseDown(Event& event) override;
    void onClick(Event& event) override;

protected:
    void paintSelf(Painter& painter) override;

private:
    Input* input_ = nullptr;
    IconButton* clearButton_ = nullptr;
    std::function<void(const std::wstring&)> onChanged_;
    std::function<void(const std::wstring&)> onSearch_;
    std::function<void(bool)> onFocusChanged_;
    bool hover_ = false;
};

} // namespace ui