#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "base/widget.h"
#include "render/image.h"

namespace ui {

// Horizontal thumbnail strip for attached note images. The widget owns no files:
// callers pass absolute image paths resolved by the data store.
class ImageStrip : public Widget {
public:
    explicit ImageStrip();

    void setImages(std::vector<std::wstring> paths);
    int count() const { return static_cast<int>(images_.size()); }
    int selectedIndex() const { return selected_; }
    void setSelectedIndex(int index);
    void setOnSelectionChanged(std::function<void(int)> callback);
    void setPlaceholder(std::wstring text);
    void clearSelection();

    Size preferredSize() const override;
    void onMouseDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    int indexAt(float x) const;
    std::vector<std::wstring> paths_;
    std::vector<std::shared_ptr<const Image>> images_;
    std::wstring placeholder_;
    int selected_ = -1;
    std::function<void(int)> onSelectionChanged_;
};

} // namespace ui