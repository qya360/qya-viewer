#pragma once

#include "base/geometry.h"

namespace ui {

class Widget;

// Layout is an independent object: it only arranges a host's children;
// it never paints and never owns widgets.
class Layout {
public:
    virtual ~Layout();
    virtual void apply(Widget& host) const = 0;
    // Preferred size of the host's content including the layout's own padding.
    virtual Size measure(const Widget& host) const = 0;
};

} // namespace ui