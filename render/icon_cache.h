#pragma once

#include <string>

namespace ui::render {

// Parses an SVG path string ("d" attribute, 24x24 viewBox) into a cached GraphicsPath.
// Returns an opaque pointer owned by the cache (valid until clearIconCache()).
void* iconPath(const std::wstring& svgPath);
void clearIconCache();

} // namespace ui::render