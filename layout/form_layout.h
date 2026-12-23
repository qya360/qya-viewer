#pragma once

#include <vector>

#include "base/layout.h"

namespace ui {

// Two-column form layout: children are taken in order as (label, field) pairs.
// Labels occupy a fixed-width leading column; fields stretch across the rest.
// An unpaired final child spans the full content width.
class FormLayout : public Layout {
public:
    FormLayout(float labelWidth, float columnGap, float rowGap, Padding padding = {});

    void apply(Widget& host) const override;
    Size measure(const Widget& host) const override;

private:
    std::vector<Widget*> visibleChildren(const Widget& host) const;

    float labelWidth_ = 80.0f;
    float columnGap_ = 12.0f;
    float rowGap_ = 10.0f;
    Padding padding_;
};

} // namespace ui