#pragma once

#include "base/layout.h"

namespace ui {

// Shows one child at a time; the current child fills the host. All other children
// are hidden.
class StackLayout : public Layout {
public:
    StackLayout() = default;
    explicit StackLayout(int currentIndex);

    void setCurrentIndex(int index);
    int currentIndex() const { return current_; }
    int count() const { return count_; }

    void apply(Widget& host) const override;
    Size measure(const Widget& host) const override;

private:
    mutable int current_ = 0;
    mutable int count_ = 0;
};

} // namespace ui