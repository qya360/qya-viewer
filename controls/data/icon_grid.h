#pragma once

#include <functional>

#include "base/model.h"
#include "base/scroll_range.h"
#include "base/widget.h"

namespace ui {

// Virtualized icon grid bound to an ItemModel. Each item
// shows IconPath as a vector icon above the Display label. Columns are derived from
// the widget width and cell size; supports selection, hover, wheel and arrow keys.
class IconGrid : public Widget {
public:
    explicit IconGrid(ItemModel* model = nullptr);

    void setModel(ItemModel* model);
    ItemModel* model() const { return model_; }
    void setCellSize(float width, float height);
    void setIconSide(float side);
    void setSelectedIndex(int index);
    // Re-reads appended rows while preserving the current scroll offset.
    void notifyRowsChanged();
    int selectedIndex() const { return selected_; }
    int columnCount() const;
    void setOnSelectionChanged(std::function<void(int)> callback);
    void setOnActivated(std::function<void(int)> callback);
    // Ctrl+Enter opens the item's containing directory.
    void setOnReveal(std::function<void(int)> callback);
    void setOnNearBottom(std::function<void()> callback);
    // Fired on right-click over an item. index is the model row, localPoint is
    // grid-local; the item is selected before the callback.
    void setOnContextMenu(std::function<void(int index, const Point& localPoint)> callback);

    Size preferredSize() const override;

    void onMouseMove(Event& event) override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onClick(Event& event) override;
    void onDoubleClick(Event& event) override;
    void onWheel(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    void syncRange();
    int indexAt(float localX, float localY) const;
    void selectIndex(int index, bool notify);
    void ensureVisible(int index);
    void notifyNearBottom();

    ItemModel* model_ = nullptr;
    ScrollRange range_;
    float cellWidth_ = 96.0f;
    float cellHeight_ = 84.0f;
    float iconSide_ = 30.0f;
    int selected_ = -1;
    int hover_ = -1;
    std::function<void(int)> onSelectionChanged_;
    std::function<void(int)> onActivated_;
    std::function<void(int)> onReveal_;
    std::function<void()> onNearBottom_;
    std::function<void(int, const Point&)> onContextMenu_;
};

} // namespace ui