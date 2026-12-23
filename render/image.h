#pragma once

#include <memory>
#include <string>
#include <vector>

#include "base/color.h"

namespace ui {

// Owns an immutable GDI+ bitmap (typically a real Windows Shell icon converted from
// an HICON). Widgets never touch GDI+ directly; Painter draws Image instances.
class Image {
public:
    Image();
    ~Image();

    // Converts a Win32 HICON into a detached 32-bit ARGB bitmap. The caller keeps
    // ownership of hicon and may destroy it after this call returns.
    static std::shared_ptr<const Image> fromHIcon(void* hicon);
    // Wraps a top-down BGRA pixel buffer into an immutable image. Screenshot and
    // capture surfaces are opaque, so alpha is normalized to 255 by default.
    static std::shared_ptr<const Image> fromBgra(const void* pixels, int width, int height, bool forceOpaque = true);
    // Loads a common image file (PNG / JPG / BMP / GIF / WebP via WIC) into a detached ARGB bitmap.
    static std::shared_ptr<const Image> fromFile(const std::wstring& path);

    bool valid() const;
    int width() const;
    int height() const;
    // Copies pixels as top-down BGRA (width * height * 4 bytes).
    bool copyBgra(std::vector<unsigned char>& out, int& outWidth, int& outHeight) const;
    bool pixelAt(int x, int y, Color& out) const;
    // Opaque Gdiplus::Bitmap* used only by Painter.
    void* nativeBitmap() const;

private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
    friend class Painter;
};

} // namespace ui