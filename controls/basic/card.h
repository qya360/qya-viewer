#pragma once

#include "base/widget.h"

namespace ui {

// Rounded translucent container. Positioning of its children is done by a Layout.
class Card : public Widget {
public:
    Card();

protected:
    void paintSelf(Painter& painter) override;
};

} // namespace ui