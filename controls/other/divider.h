#pragma once

#include "base/widget.h"

namespace ui {

// One-pixel separator line. Horizontal by default; vertical takes the full cross size.
class Divider : public Widget {
public:
    enum class Orientation { Horizontal, Vertical };

    explicit Divider(Orientation orientation = Orientation::Horizontal);

    Orientation orientation() const { return orientation_; }
    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    Orientation orientation_;
};

} // namespace ui