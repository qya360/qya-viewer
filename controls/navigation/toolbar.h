#pragma once

#include <string>

#include "base/widget.h"
#include "controls/basic/button.h"

namespace ui {

// Horizontal action bar: owns a BoxLayout and provides add methods for
// icon/text actions, separators and flexible spacers. Actions are ordinary Button
// instances; callers wire setOnClicked() on the returned pointer.
class Toolbar : public Widget {
public:
    Toolbar();

    Button* addAction(std::wstring text, std::wstring icon = L"", Button::Kind kind = Button::Kind::Ghost);
    void addSeparator();
    void addSpacer();

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;
};

} // namespace ui