#pragma once

namespace ui {

// Inclusive character range inside a displayed text (used for search highlighting).
struct TextRange {
    int start = 0;
    int length = 0;
};

} // namespace ui