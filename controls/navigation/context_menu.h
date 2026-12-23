#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "base/widget.h"
#include "controls/navigation/command_list.h"
#include "window/popup_host.h"

namespace ui {

class Page;

// Right-click style command menu. The control itself is an invisible anchor; call
// openAt(localPoint) from a mouse handler (e.g. onMouseDown with MouseButton::Right)
// to show the command list at that point in a top-level PopupHost window.
class ContextMenu : public Widget {
public:
    ContextMenu();
    ~ContextMenu() override;

    void setItems(std::vector<CommandItem> items);
    void setOnSelect(std::function<void(const std::wstring& key)> callback);

    // `localPoint` is in this widget's parent coordinate space (same space as bounds()).
    bool openAt(const Point& localPoint);
    // Explicit logical screen anchor (e.g. cursor position); scale is the owner window DPI scale.
    bool openAtScreen(const Rect& logicalScreenAnchor, float scale);
    void close();
    bool isOpen() const { return popup_.isOpen(); }

private:
    std::vector<CommandItem> items_;
    platform::PopupHost popup_;
    std::unique_ptr<Page> popupPage_;
    CommandList* list_ = nullptr;
    std::function<void(const std::wstring& key)> onSelect_;
};

} // namespace ui