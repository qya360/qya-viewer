#pragma once

#include "base/layout.h"

namespace ui {

// Lays out visible children in a row or a column. On the main axis a child uses its
// preferred size plus its share of leftover space (Widget::setStretch); on the cross
// axis it fills the content area.
class BoxLayout : public Layout {
public:
    enum class Orientation { Horizontal, Vertical };

    BoxLayout(Orientation orientation, float gap = 0.0f, Padding padding = {});

    void apply(Widget& host) const override;
    Size measure(const Widget& host) const override;

    Orientation orientation() const { return orientation_; }
    float gap() const { return gap_; }
    const Padding& padding() const { return padding_; }

private:
    Orientation orientation_;
    float gap_ = 0.0f;
    Padding padding_;
};

class HBoxLayout : public BoxLayout {
public:
    explicit HBoxLayout(float gap = 0.0f, Padding padding = {})
        : BoxLayout(Orientation::Horizontal, gap, padding) {}
};

class VBoxLayout : public BoxLayout {
public:
    explicit VBoxLayout(float gap = 0.0f, Padding padding = {})
        : BoxLayout(Orientation::Vertical, gap, padding) {}
};

} // namespace ui