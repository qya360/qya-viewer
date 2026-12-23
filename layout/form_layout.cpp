#include "layout/form_layout.h"

#include <algorithm>

#include "base/widget.h"

namespace ui {

FormLayout::FormLayout(float labelWidth, float columnGap, float rowGap, Padding padding)
    : labelWidth_(labelWidth), columnGap_(columnGap), rowGap_(rowGap), padding_(padding)
{
}

std::vector<Widget*> FormLayout::visibleChildren(const Widget& host) const
{
    std::vector<Widget*> items;
    for (const auto& child : host.children()) {
        if (child->visible()) {
            items.push_back(child.get());
        }
    }
    return items;
}

void FormLayout::apply(Widget& host) const
{
    const std::vector<Widget*> items = visibleChildren(host);
    const float contentX = padding_.left;
    const float contentW = std::max(0.0f, host.width() - padding_.left - padding_.right);
    float y = padding_.top;

    for (std::size_t i = 0; i < items.size();) {
        Widget* label = items[i];
        const bool paired = i + 1 < items.size();
        if (!paired) {
            const float h = label->preferredSize().height;
            label->setBounds(Rect{ contentX, y, contentW, h });
            y += h + rowGap_;
            break;
        }
        Widget* field = items[i + 1];
        const float rowHeight = std::max(label->preferredSize().height, field->preferredSize().height);
        const float fieldX = contentX + labelWidth_ + columnGap_;
        const float fieldW = std::max(0.0f, contentW - labelWidth_ - columnGap_);
        label->setBounds(Rect{ contentX, y, labelWidth_, rowHeight });
        field->setBounds(Rect{ fieldX, y, fieldW, rowHeight });
        y += rowHeight + rowGap_;
        i += 2;
    }
}

Size FormLayout::measure(const Widget& host) const
{
    const std::vector<Widget*> items = visibleChildren(host);
    float height = padding_.top + padding_.bottom;
    float maxRowWidth = 0.0f;
    std::size_t rows = 0;
    for (std::size_t i = 0; i < items.size();) {
        Widget* label = items[i];
        const bool paired = i + 1 < items.size();
        if (!paired) {
            height += label->preferredSize().height;
            maxRowWidth = std::max(maxRowWidth, label->preferredSize().width);
            ++rows;
            break;
        }
        Widget* field = items[i + 1];
        height += std::max(label->preferredSize().height, field->preferredSize().height);
        maxRowWidth = std::max(maxRowWidth, labelWidth_ + columnGap_ + field->preferredSize().width);
        ++rows;
        i += 2;
    }
    if (rows > 1) {
        height += rowGap_ * static_cast<float>(rows - 1);
    }
    const float width = std::max(maxRowWidth, labelWidth_ + columnGap_) + padding_.left + padding_.right;
    return Size{ width, height };
}

} // namespace ui