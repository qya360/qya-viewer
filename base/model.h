#pragma once

#include <memory>
#include <string>
#include <vector>

#include "base/text_range.h"

namespace ui {

class Image;

// Data roles for ItemModel: views ask the model for a cell's value
// under a role; they never know about files, paths or any business concept.
// SortKey is optional: when non-empty the table sorts by it instead of Display
// (lets models provide numeric/epoch ordering while still showing formatted text).
enum class ItemRole { Display, Tooltip, IconPath, Selected, SortKey };

// Abstract read-only item model consumed by VirtualList / VirtualTable / IconGrid.
class ItemModel {
public:
    virtual ~ItemModel();
    virtual int rowCount() const = 0;
    virtual int columnCount() const { return 1; }
    virtual std::wstring data(int row, int column, ItemRole role) const = 0;
    // Optional bitmap icon (e.g. a real system file icon). sizePx is the logical
    // display size; returning nullptr falls back to data(..., IconPath) SVGs.
    virtual std::shared_ptr<const Image> image(int, int, float) const { return nullptr; }
    // Optional character ranges to highlight in a displayed cell (e.g. query hits).
    virtual std::vector<TextRange> highlightRanges(int, int) const { return {}; }
};

} // namespace ui