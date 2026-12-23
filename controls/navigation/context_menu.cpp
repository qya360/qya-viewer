#include "controls/navigation/context_menu.h"

#include <utility>

#include "base/page.h"
#include "layout/box_layout.h"

namespace ui {

ContextMenu::ContextMenu()
{
    setHitTransparent(true);
    popup_.setOnClosed([this] { invalidate(); });
}

ContextMenu::~ContextMenu()
{
    popup_.close();
    popupPage_.reset();
}

void ContextMenu::setItems(std::vector<CommandItem> items)
{
    items_ = std::move(items);
    if (list_ != nullptr) {
        list_->setItems(items_);
    }
}

void ContextMenu::setOnSelect(std::function<void(const std::wstring& key)> callback)
{
    onSelect_ = std::move(callback);
}

bool ContextMenu::openAt(const Point& localPoint)
{
    Page* ownerPage = page();
    if (ownerPage == nullptr) {
        return false;
    }
    Page::ScreenAnchor anchor{};
    const Point absolute = absoluteBounds().x == 0.0f && absoluteBounds().y == 0.0f
                               ? localPoint
                               : Point{ absoluteBounds().x + localPoint.x, absoluteBounds().y + localPoint.y };
    if (!ownerPage->locateOnScreen(Rect{ absolute.x, absolute.y, 0.0f, 0.0f }, anchor)) {
        return false;
    }
    return openAtScreen(anchor.rect, anchor.scale);
}

bool ContextMenu::openAtScreen(const Rect& logicalScreenAnchor, float scale)
{
    if (items_.empty()) {
        return false;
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
    if (popup_.open(popupPage_.get(), logicalScreenAnchor, scale, platform::PopupHost::HorizontalAlign::Start, 0.0f)) {
        popupPage_->setFocus(list_);
        return true;
    }
    return false;
}

void ContextMenu::close()
{
    popup_.close();
}

} // namespace ui