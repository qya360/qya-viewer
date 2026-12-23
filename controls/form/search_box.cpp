#include "controls/form/search_box.h"

#include <utility>

#include "base/page.h"
#include "controls/basic/button.h"
#include "controls/basic/icon.h"
#include "controls/basic/icon_button.h"
#include "controls/form/input.h"
#include "layout/box_layout.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {

const wchar_t* const kIconSearch =
    L"M11 4 A7 7 0 1 0 11 18 A7 7 0 1 0 11 4 M16.2 16.2 L21 21";
const wchar_t* const kIconClose = L"M6 6 L18 18 M18 6 L6 18";

} // namespace

SearchBox::SearchBox(std::wstring placeholder)
{
    const theme::Tokens& t = theme::tokens();
    setLayout(std::make_unique<HBoxLayout>(t.spacingSm, Padding(t.spacingSm, 1.0f, 2.0f, 1.0f)));

    Icon* leading = add<Icon>(kIconSearch, t.textSecondary);
    leading->setHitTransparent(true);

    input_ = add<Input>();
    input_->setFlush(true);
    input_->setPlaceholder(std::move(placeholder));
    input_->setStretch(1.0f);
    input_->setOnChanged([this](const std::wstring& value) {
        const bool showClear = !value.empty();
        if (clearButton_->visible() != showClear) {
            clearButton_->setVisible(showClear);
            applyLayout();
            invalidate();
        }
        if (onChanged_) {
            onChanged_(value);
        }
    });
    input_->setOnSubmit([this](const std::wstring& value) {
        if (onSearch_) {
            onSearch_(value);
        }
    });
    input_->setOnFocusChanged([this](bool focused) {
        if (onFocusChanged_) {
            onFocusChanged_(focused);
        }
    });

    clearButton_ = add<IconButton>(kIconClose, Button::Kind::Ghost);
    clearButton_->setVisible(false);
    clearButton_->setOnClicked([this] {
        input_->setText(L"");
        if (clearButton_->visible()) {
            clearButton_->setVisible(false);
            applyLayout();
        }
        if (onChanged_) {
            onChanged_(L"");
        }
        focusInput();
    });
}

SearchBox::~SearchBox() = default;

void SearchBox::setText(std::wstring text)
{
    const bool empty = text.empty();
    input_->setText(std::move(text));
    if (clearButton_->visible() == empty) {
        clearButton_->setVisible(!empty);
        applyLayout();
        invalidate();
    }
}

const std::wstring& SearchBox::text() const
{
    return input_->text();
}

void SearchBox::setPlaceholder(std::wstring placeholder)
{
    input_->setPlaceholder(std::move(placeholder));
}

void SearchBox::setOnChanged(std::function<void(const std::wstring&)> callback)
{
    onChanged_ = std::move(callback);
}

void SearchBox::setOnSearch(std::function<void(const std::wstring&)> callback)
{
    onSearch_ = std::move(callback);
}

void SearchBox::setOnFocusChanged(std::function<void(bool)> callback)
{
    onFocusChanged_ = std::move(callback);
}

bool SearchBox::inputFocused() const
{
    return input_ != nullptr && input_->focused();
}

void SearchBox::focusInput()
{
    if (Page* p = page()) {
        p->setFocus(input_);
    }
}

Size SearchBox::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    return Size{ 220.0f + padding().left + padding().right,
                 t.controlHeight + padding().top + padding().bottom };
}

void SearchBox::onMouseDown(Event& event)
{
    focusInput();
    event.handled = true;
}

void SearchBox::onClick(Event&)
{
    focusInput();
}

void SearchBox::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const bool isFocused = input_ != nullptr && input_->focused();
    Color bg = t.controlBg;
    Color border = t.controlBorder;
    if (!enabled()) {
        bg = t.controlDisabledBg;
        border = t.controlBorder.withAlpha(18);
    } else if (isFocused) {
        bg = t.controlBgHover;
        border = t.accent;
    } else if (hover_) {
        bg = t.controlBgHover;
        border = t.controlBorderHover;
    }
    painter.fillRoundRect(rect, t.radiusDefault, bg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault, border, 1.0f);
    if (isFocused) {
        painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), t.radiusDefault,
                                t.focusRing, 2.0f);
    }
}

} // namespace ui