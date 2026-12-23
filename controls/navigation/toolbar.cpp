#include "controls/navigation/toolbar.h"

#include <algorithm>
#include <utility>

#include "base/layout.h"
#include "controls/other/divider.h"
#include "layout/box_layout.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {

class Spacer : public Widget {
public:
    Spacer() { setStretch(1.0f); }
    Size preferredSize() const override { return Size{ 0.0f, 0.0f }; }
};

} // namespace

Toolbar::Toolbar()
{
    const theme::Tokens& t = theme::tokens();
    setLayout(std::make_unique<HBoxLayout>(t.spacingXs, Padding(t.spacingSm, t.spacingXs, t.spacingSm, t.spacingXs)));
}

Button* Toolbar::addAction(std::wstring text, std::wstring icon, Button::Kind kind)
{
    auto* button = add<Button>(std::move(text), kind);
    if (!icon.empty()) {
        button->setIcon(icon);
    }
    applyLayout();
    invalidate();
    return button;
}

void Toolbar::addSeparator()
{
    add<Divider>(Divider::Orientation::Vertical);
    applyLayout();
    invalidate();
}

void Toolbar::addSpacer()
{
    add<Spacer>();
    applyLayout();
    invalidate();
}

Size Toolbar::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    Size measured{ 0.0f, 0.0f };
    if (layout() != nullptr) {
        measured = layout()->measure(*this);
    }
    return Size{ measured.width + padding().left + padding().right,
                 std::max(t.toolbarHeight, measured.height) + padding().top + padding().bottom };
}

void Toolbar::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    painter.strokeLine(Point{ 0.0f, height() - 0.5f }, Point{ width(), height() - 0.5f }, t.divider, 1.0f);
}

} // namespace ui