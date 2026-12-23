#pragma once

#include <vector>

#include "base/layout.h"

namespace ui {

// Equal-width column grid. Cells are registered with place(); rows size to the tallest
// preferred height in that row. Spans merge adjacent columns/rows.
class GridLayout : public Layout {
public:
    GridLayout(int columns, float columnGap = 0.0f, float rowGap = 0.0f, Padding padding = {});

    void place(Widget* widget, int row, int column, int rowSpan = 1, int columnSpan = 1);
    void apply(Widget& host) const override;
    Size measure(const Widget& host) const override;

private:
    struct Cell {
        Widget* widget = nullptr;
        int row = 0;
        int column = 0;
        int rowSpan = 1;
        int columnSpan = 1;
    };

    int rowCount() const;

    int columns_ = 1;
    float columnGap_ = 0.0f;
    float rowGap_ = 0.0f;
    Padding padding_;
    std::vector<Cell> cells_;
};

} // namespace ui