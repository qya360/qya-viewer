#include "render/image.h"

#include <windows.h>
#include <gdiplus.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace ui {

namespace {

// Returns the AND mask of an HICON as a top-down 1bpp DIB. A set bit means
// "transparent"; clear means "opaque".
bool readIconMaskAlpha(void* hiconPtr, int width, int height, std::vector<BYTE>& maskBits, int& stride)
{
    HICON hicon = static_cast<HICON>(hiconPtr);
    ICONINFO info{};
    if (!GetIconInfo(hicon, &info)) {
        return false;
    }
    bool ok = false;
    if (info.hbmMask != nullptr) {
        BITMAP bm{};
        if (GetObjectW(info.hbmMask, sizeof(bm), &bm) != 0 && bm.bmWidth >= width && bm.bmHeight >= height) {
            const int maskW = static_cast<int>(bm.bmWidth);
            stride = ((maskW + 31) / 32) * 4;
            maskBits.assign(static_cast<std::size_t>(stride) * static_cast<std::size_t>(height), 0);
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = maskW;
            bi.bmiHeader.biHeight = -height; // top-down rows
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 1;
            bi.bmiHeader.biCompression = BI_RGB;
            HDC dc = CreateCompatibleDC(nullptr);
            if (dc != nullptr) {
                ok = GetDIBits(dc, info.hbmMask, 0, static_cast<UINT>(height), maskBits.data(), &bi, DIB_RGB_COLORS) ==
                     height;
                DeleteDC(dc);
            }
        }
    }
    if (info.hbmMask != nullptr) {
        DeleteObject(info.hbmMask);
    }
    if (info.hbmColor != nullptr) {
        DeleteObject(info.hbmColor);
    }
    return ok;
}

// Builds an ARGB bitmap from the icon's colour bitmap (BGRA top-down) and repairs
// the alpha plane if the source had no usable alpha channel.
std::unique_ptr<Gdiplus::Bitmap> bitmapFromColorIcon(HICON hicon, HBITMAP colorBitmap, int& outWidth, int& outHeight)
{
    BITMAP bm{};
    if (GetObjectW(colorBitmap, sizeof(bm), &bm) == 0 || bm.bmWidth <= 0 || bm.bmHeight <= 0) {
        return nullptr;
    }
    const int w = static_cast<int>(bm.bmWidth);
    const int h = static_cast<int>(bm.bmHeight);
    std::vector<BYTE> pixels(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4u, 0);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h; // top-down rows
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(nullptr);
    if (dc == nullptr) {
        return nullptr;
    }
    const int lines = GetDIBits(dc, colorBitmap, 0, static_cast<UINT>(h), pixels.data(), &bi, DIB_RGB_COLORS);
    DeleteDC(dc);
    if (lines != h) {
        return nullptr;
    }

    bool hasZeroAlpha = false;
    bool hasNonZeroAlpha = false;
    bool hasPartialAlpha = false;
    for (std::size_t i = 3; i < pixels.size(); i += 4) {
        const BYTE a = pixels[i];
        if (a == 0) {
            hasZeroAlpha = true;
        } else {
            hasNonZeroAlpha = true;
            if (a < 255) {
                hasPartialAlpha = true;
            }
        }
    }
    const bool meaningfulAlpha = hasZeroAlpha && hasNonZeroAlpha;
    if (!meaningfulAlpha) {
        std::vector<BYTE> maskBits;
        int stride = 0;
        const bool maskOk = readIconMaskAlpha(hicon, w, h, maskBits, stride);
        bool maskHasTransparent = false;
        if (maskOk) {
            for (BYTE b : maskBits) {
                if (b != 0) {
                    maskHasTransparent = true;
                    break;
                }
            }
        }
        const bool useMask = maskOk && maskHasTransparent;
        const bool allZero = !hasNonZeroAlpha;
        for (int y = 0; y < h; ++y) {
            BYTE* row = pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(w) * 4u;
            const BYTE* maskRow =
                useMask ? maskBits.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(stride) : nullptr;
            for (int x = 0; x < w; ++x) {
                BYTE* px = row + x * 4;
                if (maskRow != nullptr) {
                    const bool transparent = ((maskRow[x >> 3] >> (7 - (x & 7))) & 1) != 0;
                    px[3] = transparent ? 0 : 255;
                } else if (allZero || (hasNonZeroAlpha && !hasPartialAlpha)) {
                    // No usable mask: a flat opaque bitmap from the shell image list
                    // carries black in its transparent corners; key that black out.
                    px[3] = (px[0] | px[1] | px[2]) != 0 ? 255 : 0;
                }
            }
        }
    }

    auto bitmap = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppARGB);
    if (bitmap->GetLastStatus() != Gdiplus::Ok) {
        return nullptr;
    }
    Gdiplus::Rect rect(0, 0, w, h);
    Gdiplus::BitmapData data{};
    if (bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        return nullptr;
    }
    for (int y = 0; y < h; ++y) {
        std::memcpy(static_cast<BYTE*>(data.Scan0) + static_cast<std::size_t>(y) * static_cast<std::size_t>(data.Stride),
                    pixels.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(w) * 4u,
                    static_cast<std::size_t>(w) * 4u);
    }
    bitmap->UnlockBits(&data);
    outWidth = w;
    outHeight = h;
    return bitmap;
}

} // namespace

struct Image::Impl {
    std::unique_ptr<Gdiplus::Bitmap> bitmap;
    int width = 0;
    int height = 0;
};

Image::Image() = default;
Image::~Image() = default;

std::shared_ptr<const Image> Image::fromHIcon(void* hiconPtr)
{
    if (hiconPtr == nullptr) {
        return nullptr;
    }
    HICON hicon = static_cast<HICON>(hiconPtr);
    int w = 0;
    int h = 0;
    std::unique_ptr<Gdiplus::Bitmap> bitmap;

    ICONINFO info{};
    if (GetIconInfo(hicon, &info)) {
        if (info.hbmColor != nullptr) {
            bitmap = bitmapFromColorIcon(hicon, info.hbmColor, w, h);
        }
        if (info.hbmMask != nullptr) {
            DeleteObject(info.hbmMask);
        }
        if (info.hbmColor != nullptr) {
            DeleteObject(info.hbmColor);
        }
    }
    if (!bitmap) {
        // Monochrome/odd icons: fall back to the GDI+ conversion.
        Gdiplus::Bitmap* raw = Gdiplus::Bitmap::FromHICON(hicon);
        if (raw == nullptr || raw->GetLastStatus() != Gdiplus::Ok) {
            delete raw;
            return nullptr;
        }
        w = static_cast<int>(raw->GetWidth());
        h = static_cast<int>(raw->GetHeight());
        if (w <= 0 || h <= 0) {
            delete raw;
            return nullptr;
        }
        bitmap.reset(raw);
    }

    auto impl = std::make_shared<Impl>();
    impl->bitmap = std::move(bitmap);
    impl->width = w;
    impl->height = h;
    auto image = std::make_shared<Image>();
    image->impl_ = std::move(impl);
    return image;
}

std::shared_ptr<const Image> Image::fromBgra(const void* pixels, int width, int height, bool forceOpaque)
{
    if (pixels == nullptr || width <= 0 || height <= 0) {
        return nullptr;
    }
    auto bitmap = std::make_unique<Gdiplus::Bitmap>(width, height, PixelFormat32bppARGB);
    if (bitmap->GetLastStatus() != Gdiplus::Ok) {
        return nullptr;
    }
    Gdiplus::Rect rect(0, 0, width, height);
    Gdiplus::BitmapData data{};
    if (bitmap->LockBits(&rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        return nullptr;
    }
    const auto* source = static_cast<const unsigned char*>(pixels);
    for (int y = 0; y < height; ++y) {
        unsigned char* destination =
            static_cast<unsigned char*>(data.Scan0) + static_cast<std::size_t>(y) * static_cast<std::size_t>(data.Stride);
        std::memcpy(destination, source + static_cast<std::size_t>(y) * static_cast<std::size_t>(width) * 4u,
                    static_cast<std::size_t>(width) * 4u);
        if (forceOpaque) {
            for (int x = 0; x < width; ++x) {
                destination[static_cast<std::size_t>(x) * 4u + 3u] = 255;
            }
        }
    }
    bitmap->UnlockBits(&data);

    auto impl = std::make_shared<Impl>();
    impl->bitmap = std::move(bitmap);
    impl->width = width;
    impl->height = height;
    auto image = std::make_shared<Image>();
    image->impl_ = std::move(impl);
    return image;
}

std::shared_ptr<const Image> Image::fromFile(const std::wstring& path)
{
    if (path.empty()) {
        return nullptr;
    }
    std::unique_ptr<Gdiplus::Bitmap> source(Gdiplus::Bitmap::FromFile(path.c_str()));
    if (!source || source->GetLastStatus() != Gdiplus::Ok) {
        return nullptr;
    }
    const int w = static_cast<int>(source->GetWidth());
    const int h = static_cast<int>(source->GetHeight());
    if (w <= 0 || h <= 0) {
        return nullptr;
    }
    auto bitmap = std::make_unique<Gdiplus::Bitmap>(w, h, PixelFormat32bppARGB);
    if (bitmap->GetLastStatus() != Gdiplus::Ok) {
        return nullptr;
    }
    Gdiplus::Graphics graphics(bitmap.get());
    graphics.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
    graphics.DrawImage(source.get(), 0, 0, w, h);
    if (graphics.GetLastStatus() != Gdiplus::Ok) {
        return nullptr;
    }
    auto impl = std::make_shared<Impl>();
    impl->bitmap = std::move(bitmap);
    impl->width = w;
    impl->height = h;
    auto image = std::make_shared<Image>();
    image->impl_ = std::move(impl);
    return image;
}

bool Image::copyBgra(std::vector<unsigned char>& out, int& outWidth, int& outHeight) const
{
    outWidth = 0;
    outHeight = 0;
    if (!valid() || impl_->width <= 0 || impl_->height <= 0) {
        return false;
    }
    Gdiplus::Bitmap converted(impl_->width, impl_->height, PixelFormat32bppARGB);
    if (converted.GetLastStatus() != Gdiplus::Ok) {
        return false;
    }
    Gdiplus::Graphics graphics(&converted);
    graphics.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
    graphics.DrawImage(impl_->bitmap.get(), 0, 0, impl_->width, impl_->height);

    Gdiplus::Rect rect(0, 0, impl_->width, impl_->height);
    Gdiplus::BitmapData data{};
    if (converted.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
        return false;
    }
    out.resize(static_cast<std::size_t>(impl_->width) * static_cast<std::size_t>(impl_->height) * 4u);
    for (int y = 0; y < impl_->height; ++y) {
        const auto* source =
            static_cast<const unsigned char*>(data.Scan0) + static_cast<std::size_t>(y) * static_cast<std::size_t>(data.Stride);
        std::memcpy(out.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(impl_->width) * 4u, source,
                    static_cast<std::size_t>(impl_->width) * 4u);
    }
    converted.UnlockBits(&data);
    outWidth = impl_->width;
    outHeight = impl_->height;
    return true;
}

bool Image::pixelAt(int x, int y, Color& out) const
{
    if (!valid() || x < 0 || y < 0 || x >= impl_->width || y >= impl_->height) {
        return false;
    }
    Gdiplus::Color pixel;
    if (impl_->bitmap->GetPixel(x, y, &pixel) != Gdiplus::Ok) {
        return false;
    }
    out = Color::rgba(pixel.GetR(), pixel.GetG(), pixel.GetB(), pixel.GetA());
    return true;
}

bool Image::valid() const
{
    return impl_ != nullptr && impl_->bitmap != nullptr;
}

int Image::width() const
{
    return impl_ != nullptr ? impl_->width : 0;
}

int Image::height() const
{
    return impl_ != nullptr ? impl_->height : 0;
}

void* Image::nativeBitmap() const
{
    return impl_ != nullptr ? impl_->bitmap.get() : nullptr;
}

} // namespace ui