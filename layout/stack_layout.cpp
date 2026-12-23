#include "layout/stack_layout.h"

#include <algorithm>

#include "base/widget.h"

namespace ui {

StackLayout::StackLayout(int currentIndex) : current_(currentIndex)
{
}

void StackLayout::setCurrentIndex(int index)
{
    current_ = index;
}

void StackLayout::apply(Widget& host) const
{
    count_ = static_cast<int>(host.children().size());
    if (count_ == 0) {
        return;
    }
    current_ = std::clamp(current_, 0, count_ - 1);
    const Rect full{ 0.0f, 0.0f, host.width(), host.height() };
    int index = 0;
    for (const auto& child : host.children()) {
        const bool active = index == current_;
        child->setVisible(active);
        if (active) {
            child->setBounds(full);
        }
        ++index;
    }
}

Size StackLayout::measure(const Widget& host) const
{
    if (host.children().empty()) {
        return Size{ 0.0f, 0.0f };
    }
    // Only the current page dictates the stack's size hint.
    const int index = std::clamp(current_, 0, static_cast<int>(host.children().size()) - 1);
    return host.children()[static_cast<std::size_t>(index)]->preferredSize();
}

} // namespace ui