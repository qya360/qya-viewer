#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "base/widget.h"
#include "controls/navigation/command_list.h"
#include "window/popup_host.h"

namespace ui {

class Button;
class Page;

// Icon trigger that opens a command menu in a top-level PopupHost window. Items are
// plain label/key pairs; what a key means is decided by the caller through setOnSelect().
class Menu : public Widget {
public:
    using Item = CommandItem;

    explicit Menu(std::wstring triggerIcon = L"", std::vector<Item> items = {});
    ~Menu() override;

    void setTriggerIcon(std::wstring svgPath);
    void setTriggerIconSize(float size);
    void setItems(std::vector<Item> items);
    void setOnSelect(std::function<void(const std::wstring& key)> callback);

    void open();
    void close();
    bool isOpen() const { return popup_.isOpen(); }

    Size preferredSize() const override;

private:
    Button* trigger_ = nullptr;
    std::vector<Item> items_;
    platform::PopupHost popup_;
    std::unique_ptr<Page> popupPage_;
    CommandList* list_ = nullptr;
    std::function<void(const std::wstring& key)> onSelect_;
};

} // namespace ui