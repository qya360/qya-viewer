#include "controls/navigation/menu.h"

#include <algorithm>
#include <utility>

#include "base/page.h"
#include "controls/basic/button.h"
#include "layout/box_layout.h"
#include "theme/tokens.h"

namespace ui {

namespace {

// Single-child fill layout: the trigger button occupies the whole Menu bounds.
class FillLayout : public Layout {
public:
    void apply(Widget& host) const override
    {
        for (const auto& child : host.children()) {
            child->setBounds(Rect{ 0.0f, 0.0f, host.width(), host.height() });
        }
    }

    Size measure(const Widget& host) const override
    {
        return Size{ host.width(), host.height() };
    }
};

} // namespace

Menu::Menu(std::wstring triggerIcon, std::vector<Item> items) : items_(std::move(items))
{
    trigger_ = add<Button>(L"", Button::Kind::Ghost);
    trigger_->setIconOnly(true);
    if (!triggerIcon.empty()) {
        trigger_->setIcon(triggerIcon);
    }
    setLayout(std::make_unique<FillLayout>());
    trigger_->setStretch(1.0f);
    trigger_->setOnClicked([this] {
        if (popup_.isOpen()) {
            close();
        } else {
            open();
        }
    });
    popup_.setOnClosed([this] { invalidate(); });
}

Menu::~Menu()
{
    popup_.close();
    popupPage_.reset();
}

void Menu::setTriggerIcon(std::wstring svgPath)
{
    trigger_->setIcon(svgPath);
}

void Menu::setTriggerIconSize(float size)
{
    trigger_->setIconSize(size);
}

void Menu::setItems(std::vector<Item> items)
{
    items_ = std::move(items);
    if (list_ != nullptr) {
        list_->setItems(items_);
    }
}

void Menu::setOnSelect(std::function<void(const std::wstring& key)> callback)
{
    onSelect_ = std::move(callback);
}

void Menu::open()
{
    Page* ownerPage = page();
    if (ownerPage == nullptr || items_.empty()) {
        return;
    }
    Page::ScreenAnchor anchor{};
    if (!ownerPage->locateOnScreen(absoluteBounds(), anchor)) {
        return;
    }
    if (popupPage_ == nullptr) {
        popupPage_ = std::make_unique<Page>();
        popupPage_->setLayout(std::make_unique<HBoxLayout>());
        list_ = popupPage_->add<CommandList>();
        list_->setStretch(1.0f);
        list_->setOnPick([this](const std::wstring& key) {
            close();
            if (onSelect_ && !key.empty()) {
                onSelect_(key);
            }
        });
    }
    list_->setItems(items_);
    if (popup_.open(popupPage_.get(), anchor.rect, anchor.scale, platform::PopupHost::HorizontalAlign::End, 2.0f)) {
        popupPage_->setFocus(list_);
    }
    // Opening the popup takes the pointer context away from the trigger; clear its
    // hover state so the menu icon never stays highlighted behind the popup.
    trigger_->onMouseLeave();
    invalidate();
}

void Menu::close()
{
    popup_.close();
}

Size Menu::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    const float side = t.controlHeight;
    return Size{ side + padding().left + padding().right, side + padding().top + padding().bottom };
}

} // namespace ui