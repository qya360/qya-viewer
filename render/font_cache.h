#pragma once

#include <string>

#include "base/geometry.h"

namespace ui::render {

// Process-lifetime cache of GDI+ fonts and an offscreen measuring context.
// Returned font pointers are owned by the cache and valid until clearCaches().
void* font(const std::wstring& family, float pixelSize, bool bold);
Size measureText(const std::wstring& family, float pixelSize, bool bold, const std::wstring& text);
void clearFontCache();

} // namespace ui::render