#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/widget.h"

namespace ui {

// One command entry: `label` is what the user sees, `key` is the opaque value reported
// back through the pick callback. Business meaning of a key belongs to the caller.
struct CommandItem {
    std::wstring label;
    std::wstring key;
};

// Shared popup command list used by Menu, ContextMenu and Dropdown. It paints the
// floating panel, handles hover and keyboard navigation and reports the picked key.
// It knows nothing about the trigger that opened it.
class CommandList : public Widget {
public:
    explicit CommandList(std::vector<CommandItem> items = {});

    void setItems(std::vector<CommandItem> items);
    const std::vector<CommandItem>& items() const { return items_; }
    void setMinWidth(float minWidth);
    void setOnPick(std::function<void(const std::wstring& key)> callback);

    Size preferredSize() const override;

    void onMouseMove(Event& event) override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onClick(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    int indexAt(float localY) const;
    void pick(int index);

    std::vector<CommandItem> items_;
    int hover_ = -1;
    float minWidth_ = 130.0f;
    std::function<void(const std::wstring&)> onPick_;
};

} // namespace ui