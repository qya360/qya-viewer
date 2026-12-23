#include "layout/box_layout.h"

#include <algorithm>
#include <vector>

#include "base/widget.h"

namespace ui {

BoxLayout::BoxLayout(Orientation orientation, float gap, Padding padding)
    : orientation_(orientation), gap_(gap), padding_(padding)
{
}

void BoxLayout::apply(Widget& host) const
{
    const bool horizontal = orientation_ == Orientation::Horizontal;
    const float contentX = padding_.left;
    const float contentY = padding_.top;
    const float contentW = std::max(0.0f, host.width() - padding_.left - padding_.right);
    const float contentH = std::max(0.0f, host.height() - padding_.top - padding_.bottom);

    std::vector<Widget*> items;
    for (const auto& child : host.children()) {
        if (child->visible()) {
            items.push_back(child.get());
        }
    }
    if (items.empty()) {
        return;
    }

    float fixedMain = 0.0f;
    float totalStretch = 0.0f;
    for (Widget* item : items) {
        const Size pref = item->preferredSize();
        fixedMain += horizontal ? pref.width : pref.height;
        totalStretch += std::max(0.0f, item->stretch());
    }
    if (items.size() > 1) {
        fixedMain += gap_ * static_cast<float>(items.size() - 1);
    }
    const float mainExtent = horizontal ? contentW : contentH;
    const float remaining = std::max(0.0f, mainExtent - fixedMain);

    float cursor = horizontal ? contentX : contentY;
    for (size_t i = 0; i < items.size(); ++i) {
        Widget* item = items[i];
        const Size pref = item->preferredSize();
        float mainSize = horizontal ? pref.width : pref.height;
        if (totalStretch > 0.0f && item->stretch() > 0.0f) {
            mainSize += remaining * (item->stretch() / totalStretch);
        }
        if (horizontal) {
            item->setBounds(Rect{ cursor, contentY, mainSize, contentH });
            cursor += mainSize + gap_;
        } else {
            item->setBounds(Rect{ contentX, cursor, contentW, mainSize });
            cursor += mainSize + gap_;
        }
    }
}

Size BoxLayout::measure(const Widget& host) const
{
    const bool horizontal = orientation_ == Orientation::Horizontal;
    float mainTotal = 0.0f;
    float crossMax = 0.0f;
    size_t count = 0;
    for (const auto& child : host.children()) {
        if (!child->visible()) {
            continue;
        }
        const Size pref = child->preferredSize();
        mainTotal += horizontal ? pref.width : pref.height;
        crossMax = std::max(crossMax, horizontal ? pref.height : pref.width);
        ++count;
    }
    if (count > 1) {
        mainTotal += gap_ * static_cast<float>(count - 1);
    }
    if (horizontal) {
        return Size{ mainTotal + padding_.left + padding_.right, crossMax + padding_.top + padding_.bottom };
    }
    return Size{ crossMax + padding_.left + padding_.right, mainTotal + padding_.top + padding_.bottom };
}

} // namespace ui