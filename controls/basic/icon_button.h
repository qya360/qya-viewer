#pragma once

#include "controls/basic/button.h"

namespace ui {

// Icon-only button: a Button in icon-only form (same state machine as Button).
class IconButton : public Button {
public:
    explicit IconButton(const std::wstring& svgPath = L"", Kind kind = Kind::Default);

    Size preferredSize() const override;
};

} // namespace ui