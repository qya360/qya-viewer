#pragma once

#include <string>

#include "base/geometry.h"

namespace ui::render {

// Process-lifetime cache of GDI+ fonts and an offscreen measuring context.
// Returned font pointers are owned by the cache and valid until clearCaches().
void* font(const std::wstring& family, float pixelSize, bool bold);
Size measureText(const std::wstring& family, float pixelSize, bool bold, const std::wstring& text);
// Rich-text style variants: italic/underline/strike are native GDI+ font styles.
void* fontStyled(const std::wstring& family, float pixelSize, bool bold, bool italic, bool underline, bool strike);
Size measureTextStyled(const std::wstring& family, float pixelSize, bool bold, bool italic, bool underline,
                       bool strike, const std::wstring& text);
void clearFontCache();

} // namespace ui::render