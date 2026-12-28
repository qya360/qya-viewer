#include "render/painter.h"

#include <windows.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>

#include "render/font_cache.h"
#include "render/icon_cache.h"
#include "render/image.h"
#include "theme/tokens.h"

namespace ui {
namespace {

Gdiplus::Graphics* toGraphics(void* native)
{
    return static_cast<Gdiplus::Graphics*>(native);
}

Gdiplus::Color toGdiplus(const Color& color)
{
    return Gdiplus::Color(color.a, color.r, color.g, color.b);
}

void addRoundRect(Gdiplus::GraphicsPath& path, const Rect& rect, float radius)
{
    if (radius <= 0.0f) {
        path.AddRectangle(Gdiplus::RectF(rect.x, rect.y, rect.width, rect.height));
        return;
    }
    const float r = std::min(radius, std::min(rect.width, rect.height) * 0.5f);
    if (r <= 0.0f) {
        path.AddRectangle(Gdiplus::RectF(rect.x, rect.y, rect.width, rect.height));
        return;
    }
    const float x = rect.x;
    const float y = rect.y;
    const float w = rect.width;
    const float h = rect.height;
    path.AddArc(x, y, 2.0f * r, 2.0f * r, 180.0f, 90.0f);
    path.AddArc(x + w - 2.0f * r, y, 2.0f * r, 2.0f * r, 270.0f, 90.0f);
    path.AddArc(x + w - 2.0f * r, y + h - 2.0f * r, 2.0f * r, 2.0f * r, 0.0f, 90.0f);
    path.AddArc(x, y + h - 2.0f * r, 2.0f * r, 2.0f * r, 90.0f, 90.0f);
    path.CloseFigure();
}

} // namespace

Painter::Painter(void* nativeGraphics, float dpiScale)
    : gdiGraphics_(nativeGraphics), dpiScale_(dpiScale)
{
    if (auto* g = toGraphics(gdiGraphics_)) {
        g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    }
}

Painter::~Painter() = default;

void Painter::save()
{
    auto* g = toGraphics(gdiGraphics_);
    if (g == nullptr || stateDepth_ >= 64) {
        return;
    }
    stateStack_[stateDepth_++] = static_cast<std::uintptr_t>(g->Save());
}

void Painter::restore()
{
    auto* g = toGraphics(gdiGraphics_);
    if (g == nullptr || stateDepth_ <= 0) {
        return;
    }
    g->Restore(static_cast<Gdiplus::GraphicsState>(stateStack_[--stateDepth_]));
}

void Painter::translate(float dx, float dy)
{
    if (auto* g = toGraphics(gdiGraphics_)) {
        g->TranslateTransform(dx, dy);
    }
}

void Painter::scale(float sx, float sy)
{
    if (auto* g = toGraphics(gdiGraphics_)) {
        g->ScaleTransform(sx, sy);
    }
}

void Painter::clipRect(const Rect& rect)
{
    if (auto* g = toGraphics(gdiGraphics_)) {
        g->SetClip(Gdiplus::RectF(rect.x, rect.y, rect.width, rect.height), Gdiplus::CombineModeIntersect);
    }
}

void Painter::clipEllipse(const Rect& rect)
{
    if (auto* g = toGraphics(gdiGraphics_)) {
        Gdiplus::GraphicsPath path;
        path.AddEllipse(Gdiplus::RectF(rect.x, rect.y, rect.width, rect.height));
        g->SetClip(&path, Gdiplus::CombineModeIntersect);
    }
}

void Painter::clear(const Color& color)
{
    if (auto* g = toGraphics(gdiGraphics_)) {
        g->Clear(toGdiplus(color));
    }
}

void Painter::fillRect(const Rect& rect, const Color& color)
{
    if (rect.empty() || color.transparent()) {
        return;
    }
    auto* g = toGraphics(gdiGraphics_);
    Gdiplus::SolidBrush brush(toGdiplus(color));
    g->FillRectangle(&brush, rect.x, rect.y, rect.width, rect.height);
}

void Painter::fillRoundRect(const Rect& rect, float radius, const Color& color)
{
    if (rect.empty() || color.transparent()) {
        return;
    }
    Gdiplus::GraphicsPath path;
    addRoundRect(path, rect, radius);
    Gdiplus::SolidBrush brush(toGdiplus(color));
    toGraphics(gdiGraphics_)->FillPath(&brush, &path);
}

void Painter::fillRoundRectGradient(const Rect& rect, float radius, const Color& top, const Color& bottom)
{
    if (rect.empty()) {
        return;
    }
    Gdiplus::GraphicsPath path;
    addRoundRect(path, rect, radius);
    Gdiplus::LinearGradientBrush brush(Gdiplus::RectF(rect.x, rect.y, rect.width, rect.height), toGdiplus(top),
                                       toGdiplus(bottom), 90.0f);
    toGraphics(gdiGraphics_)->FillPath(&brush, &path);
}

void Painter::strokeRoundRect(const Rect& rect, float radius, const Color& color, float width)
{
    if (rect.empty() || color.transparent()) {
        return;
    }
    Gdiplus::GraphicsPath path;
    addRoundRect(path, rect, radius);
    Gdiplus::Pen pen(toGdiplus(color), width);
    toGraphics(gdiGraphics_)->DrawPath(&pen, &path);
}

void Painter::fillEllipse(const Rect& rect, const Color& color)
{
    if (rect.empty() || color.transparent()) {
        return;
    }
    Gdiplus::SolidBrush brush(toGdiplus(color));
    toGraphics(gdiGraphics_)->FillEllipse(&brush, rect.x, rect.y, rect.width, rect.height);
}

void Painter::strokeEllipse(const Rect& rect, const Color& color, float width)
{
    if (rect.empty() || color.transparent()) {
        return;
    }
    Gdiplus::Pen pen(toGdiplus(color), width);
    toGraphics(gdiGraphics_)->DrawEllipse(&pen, rect.x, rect.y, rect.width, rect.height);
}

void Painter::strokeArc(const Rect& rect, float startAngle, float sweepAngle, const Color& color, float width)
{
    if (rect.empty() || color.transparent()) {
        return;
    }
    Gdiplus::Pen pen(toGdiplus(color), width);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    toGraphics(gdiGraphics_)->DrawArc(&pen, rect.x, rect.y, rect.width, rect.height, startAngle, sweepAngle);
}

void Painter::strokeLine(const Point& from, const Point& to, const Color& color, float width)
{
    if (color.transparent()) {
        return;
    }
    Gdiplus::Pen pen(toGdiplus(color), width);
    toGraphics(gdiGraphics_)->DrawLine(&pen, from.x, from.y, to.x, to.y);
}

void Painter::drawText(const std::wstring& text, const Rect& rect, const Color& color, float fontSize,
                       FontWeight weight, TextAlign align, TextVAlign valign, bool ellipsis,
                       const std::wstring& fontFamily)
{
    if (text.empty() || rect.empty() || color.transparent()) {
        return;
    }
    auto* g = toGraphics(gdiGraphics_);
    const std::wstring& family = fontFamily.empty() ? theme::tokens().fontFamily : fontFamily;
    auto* font = static_cast<Gdiplus::Font*>(render::font(family, fontSize, weight != FontWeight::Regular));
    Gdiplus::StringFormat format;
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    format.SetAlignment(align == TextAlign::Left ? Gdiplus::StringAlignmentNear
                        : align == TextAlign::Center ? Gdiplus::StringAlignmentCenter
                                                     : Gdiplus::StringAlignmentFar);
    format.SetLineAlignment(valign == TextVAlign::Top ? Gdiplus::StringAlignmentNear
                           : valign == TextVAlign::Middle ? Gdiplus::StringAlignmentCenter
                                                          : Gdiplus::StringAlignmentFar);
    format.SetTrimming(ellipsis ? Gdiplus::StringTrimmingEllipsisCharacter : Gdiplus::StringTrimmingNone);
    // GDI+ centers text by the font line box, which already matches the optical center of
    // the glyphs; any artificial vertical nudge makes labels drift away from adjacent icons.
    Gdiplus::RectF layout(rect.x, rect.y, rect.width, rect.height);
    Gdiplus::SolidBrush brush(toGdiplus(color));
    g->DrawString(text.c_str(), static_cast<INT>(text.size()), font, layout, &format, &brush);
}

void Painter::drawTextStyled(const std::wstring& text, const Rect& rect, const Color& color, float fontSize,
                             FontWeight weight, bool italic, bool underline, bool strike, TextAlign align,
                             TextVAlign valign, bool ellipsis, const std::wstring& fontFamily)
{
    if (text.empty() || rect.empty() || color.transparent()) {
        return;
    }
    auto* g = toGraphics(gdiGraphics_);
    const std::wstring& family = fontFamily.empty() ? theme::tokens().fontFamily : fontFamily;
    auto* font = static_cast<Gdiplus::Font*>(render::fontStyled(family, fontSize, weight != FontWeight::Regular,
                                                                   italic, underline, strike));
    Gdiplus::StringFormat format;
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    format.SetAlignment(align == TextAlign::Left ? Gdiplus::StringAlignmentNear
                        : align == TextAlign::Center ? Gdiplus::StringAlignmentCenter
                                                     : Gdiplus::StringAlignmentFar);
    format.SetLineAlignment(valign == TextVAlign::Top ? Gdiplus::StringAlignmentNear
                           : valign == TextVAlign::Middle ? Gdiplus::StringAlignmentCenter
                                                          : Gdiplus::StringAlignmentFar);
    format.SetTrimming(ellipsis ? Gdiplus::StringTrimmingEllipsisCharacter : Gdiplus::StringTrimmingNone);
    Gdiplus::RectF layout(rect.x, rect.y, rect.width, rect.height);
    Gdiplus::SolidBrush brush(toGdiplus(color));
    g->DrawString(text.c_str(), static_cast<INT>(text.size()), font, layout, &format, &brush);
}

Size Painter::measureText(const std::wstring& text, float fontSize, FontWeight weight)
{
    return render::measureText(theme::tokens().fontFamily, fontSize, weight != FontWeight::Regular, text);
}

void Painter::drawTextHighlighted(const std::wstring& text, const Rect& rect, const Color& color,
                                  const Color& highlightColor, const Color& highlightBackground,
                                  const std::vector<TextRange>& ranges, float fontSize, FontWeight weight,
                                  TextAlign align, TextVAlign valign)
{
    if (text.empty() || rect.empty() || color.transparent()) {
        return;
    }
    if (ranges.empty()) {
        drawText(text, rect, color, fontSize, weight, align, valign, true);
        return;
    }
    std::vector<TextRange> normalized;
    normalized.reserve(ranges.size());
    const int textLength = static_cast<int>(text.size());
    for (const TextRange& raw : ranges) {
        const int start = std::max(0, std::min(raw.start, textLength));
        const int end = std::max(start, std::min(raw.start + raw.length, textLength));
        if (end <= start) {
            continue;
        }
        if (!normalized.empty() && start <= normalized.back().start + normalized.back().length) {
            const int mergedEnd = std::max(normalized.back().start + normalized.back().length, end);
            normalized.back().length = mergedEnd - normalized.back().start;
        } else {
            normalized.push_back(TextRange{ start, end - start });
        }
    }
    if (normalized.empty()) {
        drawText(text, rect, color, fontSize, weight, align, valign, true);
        return;
    }
    const theme::Tokens& t = theme::tokens();
    const std::wstring& family = t.fontFamily;
    const bool bold = weight != FontWeight::Regular;
    const float totalWidth = render::measureText(family, fontSize, bold, text).width;
    float startX = rect.x;
    if (align == TextAlign::Center && totalWidth <= rect.width) {
        startX = rect.x + (rect.width - totalWidth) * 0.5f;
    } else if (align == TextAlign::Right && totalWidth <= rect.width) {
        startX = rect.x + rect.width - totalWidth;
    }
    const bool overflow = totalWidth > rect.width;
    const float highlightH = fontSize * 1.35f;
    const float highlightY = rect.y + (rect.height - highlightH) * 0.5f;

    save();
    clipRect(rect);
    float cursor = startX;
    std::size_t index = 0;
    for (const TextRange& range : normalized) {
        const int start = range.start;
        const int end = range.start + range.length;
        if (start > static_cast<int>(index)) {
            const std::wstring segment = text.substr(index, static_cast<std::size_t>(start) - index);
            const float segmentW = render::measureText(family, fontSize, bold, segment).width;
            drawText(segment, Rect{ cursor, rect.y, segmentW + 2.0f, rect.height }, color, fontSize, weight,
                     TextAlign::Left, valign, false, family);
            cursor += segmentW;
        }
        const std::wstring hit = text.substr(static_cast<std::size_t>(start),
                                             static_cast<std::size_t>(end - start));
        const float hitW = render::measureText(family, fontSize, bold, hit).width;
        if (!overflow || cursor < rect.x + rect.width) {
            const Rect bg{ cursor - 1.0f, highlightY, hitW + 2.0f, highlightH };
            if (!highlightBackground.transparent()) {
                fillRoundRect(bg, 3.0f, highlightBackground);
            }
            drawText(hit, Rect{ cursor, rect.y, hitW + 2.0f, rect.height }, highlightColor, fontSize,
                     FontWeight::Medium, TextAlign::Left, valign, false, family);
        }
        cursor += hitW;
        index = static_cast<std::size_t>(end);
    }
    if (index < text.size()) {
        const std::wstring tail = text.substr(index);
        const float tailW = render::measureText(family, fontSize, bold, tail).width;
        drawText(tail, Rect{ cursor, rect.y, tailW + 2.0f, rect.height }, color, fontSize, weight, TextAlign::Left,
                 valign, false, family);
    }
    if (overflow) {
        const float ellipsisW = render::measureText(family, fontSize, bold, L"…").width;
        drawText(L"…", Rect{ rect.x + rect.width - ellipsisW, rect.y, ellipsisW + 1.0f, rect.height }, color,
                 fontSize, weight, TextAlign::Left, valign, false, family);
    }
    restore();
}

void Painter::drawIcon(const std::wstring& svgPath, const Rect& rect, const Color& color, float strokeWidth)
{
    if (svgPath.empty() || rect.empty() || color.transparent()) {
        return;
    }
    auto* path = static_cast<Gdiplus::GraphicsPath*>(render::iconPath(svgPath));
    if (path == nullptr || path->GetPointCount() == 0) {
        return;
    }
    // Align the path's visual bounding-box center to the target center (same rule as the
    // legacy kui renderer) so flat and square icons share a common optical center.
    Gdiplus::RectF box{};
    path->GetBounds(&box);
    if (box.Width <= 0.0f || box.Height <= 0.0f) {
        return;
    }
    const float side = std::min(rect.width, rect.height);
    const float scale = side / 24.0f;
    const float boxCx = box.X + box.Width * 0.5f;
    const float boxCy = box.Y + box.Height * 0.5f;
    const float targetCx = rect.x + rect.width * 0.5f;
    const float targetCy = rect.y + rect.height * 0.5f;
    auto* g = toGraphics(gdiGraphics_);
    const Gdiplus::GraphicsState saved = g->Save();
    g->TranslateTransform(targetCx - boxCx * scale, targetCy - boxCy * scale);
    g->ScaleTransform(scale, scale);
    // Pen width is expressed in the 24-unit viewBox space so it appears as strokeWidth logical px.
    Gdiplus::Pen pen(toGdiplus(color), scale > 0.0f ? strokeWidth / scale : strokeWidth);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    g->DrawPath(&pen, path);
    g->Restore(saved);
}

void Painter::drawImage(const std::shared_ptr<const Image>& image, const Rect& rect)
{
    drawImageRegion(image, Rect{ 0.0f, 0.0f, static_cast<float>(image ? image->width() : 0),
                                static_cast<float>(image ? image->height() : 0) },
                    rect, true);
}

void Painter::drawImageRegion(const std::shared_ptr<const Image>& image, const Rect& sourcePixels, const Rect& dest,
                              bool smooth)
{
    if (!image || !image->valid() || sourcePixels.empty() || dest.empty()) {
        return;
    }
    auto* g = toGraphics(gdiGraphics_);
    if (g == nullptr || image->nativeBitmap() == nullptr) {
        return;
    }
    const Gdiplus::GraphicsState saved = g->Save();
    g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    g->SetInterpolationMode(smooth ? Gdiplus::InterpolationModeHighQualityBicubic
                                   : Gdiplus::InterpolationModeNearestNeighbor);
    g->SetPixelOffsetMode(smooth ? Gdiplus::PixelOffsetModeHighQuality : Gdiplus::PixelOffsetModeHalf);
    g->DrawImage(static_cast<Gdiplus::Bitmap*>(image->nativeBitmap()),
                 Gdiplus::RectF(dest.x, dest.y, dest.width, dest.height), sourcePixels.x, sourcePixels.y,
                 sourcePixels.width, sourcePixels.height, Gdiplus::UnitPixel);
    g->Restore(saved);
}

void Painter::drawImagePixelated(const std::shared_ptr<const Image>& image, const Rect& sourcePixels,
                                 const Rect& dest, int blockSize)
{
    if (!image || !image->valid() || sourcePixels.empty() || dest.empty() || blockSize <= 0) {
        return;
    }
    auto* source = static_cast<Gdiplus::Bitmap*>(image->nativeBitmap());
    if (source == nullptr) {
        return;
    }
    const int imageW = image->width();
    const int imageH = image->height();
    const int srcLeft = std::clamp(static_cast<int>(std::floor(sourcePixels.x)), 0, std::max(0, imageW - 1));
    const int srcTop = std::clamp(static_cast<int>(std::floor(sourcePixels.y)), 0, std::max(0, imageH - 1));
    const int srcRight = std::clamp(static_cast<int>(std::ceil(sourcePixels.right())), srcLeft + 1, imageW);
    const int srcBottom = std::clamp(static_cast<int>(std::ceil(sourcePixels.bottom())), srcTop + 1, imageH);
    if (srcRight <= srcLeft || srcBottom <= srcTop) {
        return;
    }
    const int blocksX = std::max(1, static_cast<int>(std::ceil(dest.width / static_cast<float>(blockSize))));
    const int blocksY = std::max(1, static_cast<int>(std::ceil(dest.height / static_cast<float>(blockSize))));

    Gdiplus::Bitmap blockBitmap(blocksX, blocksY, PixelFormat32bppARGB);
    if (blockBitmap.GetLastStatus() != Gdiplus::Ok) {
        return;
    }
    Gdiplus::Rect sourceRect(srcLeft, srcTop, srcRight - srcLeft, srcBottom - srcTop);
    Gdiplus::BitmapData sourceData{};
    if (source->LockBits(&sourceRect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &sourceData) != Gdiplus::Ok) {
        return;
    }
    Gdiplus::Rect smallRect(0, 0, blocksX, blocksY);
    Gdiplus::BitmapData smallData{};
    if (blockBitmap.LockBits(&smallRect, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &smallData) != Gdiplus::Ok) {
        source->UnlockBits(&sourceData);
        return;
    }
    const int srcW = srcRight - srcLeft;
    const int srcH = srcBottom - srcTop;
    for (int by = 0; by < blocksY; ++by) {
        auto* row = static_cast<unsigned char*>(smallData.Scan0) +
                    static_cast<std::size_t>(by) * static_cast<std::size_t>(smallData.Stride);
        const int y0 = by * srcH / blocksY;
        const int y1 = std::max(y0 + 1, (by + 1) * srcH / blocksY);
        const int stepY = std::max(1, (y1 - y0) / 4);
        for (int bx = 0; bx < blocksX; ++bx) {
            const int x0 = bx * srcW / blocksX;
            const int x1 = std::max(x0 + 1, (bx + 1) * srcW / blocksX);
            const int stepX = std::max(1, (x1 - x0) / 4);
            unsigned long long sumR = 0;
            unsigned long long sumG = 0;
            unsigned long long sumB = 0;
            unsigned long long count = 0;
            for (int sy = y0; sy < y1; sy += stepY) {
                const auto* srcRow = static_cast<const unsigned char*>(sourceData.Scan0) +
                                     static_cast<std::size_t>(std::clamp(sy, 0, srcH - 1)) *
                                         static_cast<std::size_t>(sourceData.Stride);
                for (int sx = x0; sx < x1; sx += stepX) {
                    const unsigned char* pixel = srcRow + static_cast<std::size_t>(std::clamp(sx, 0, srcW - 1)) * 4u;
                    sumB += pixel[0];
                    sumG += pixel[1];
                    sumR += pixel[2];
                    ++count;
                }
            }
            const unsigned long long denom = std::max<unsigned long long>(1, count);
            const unsigned char avgR = static_cast<unsigned char>(sumR / denom);
            const unsigned char avgG = static_cast<unsigned char>(sumG / denom);
            const unsigned char avgB = static_cast<unsigned char>(sumB / denom);
            // Neutralize ClearType subpixel fringes so censor blocks read as clean gray tiles.
            const unsigned char gray = static_cast<unsigned char>(
                (static_cast<unsigned int>(avgR) * 299u + static_cast<unsigned int>(avgG) * 587u +
                 static_cast<unsigned int>(avgB) * 114u) / 1000u);
            unsigned char* target = row + static_cast<std::size_t>(bx) * 4u;
            target[0] = gray;
            target[1] = gray;
            target[2] = gray;
            target[3] = 255;
        }
    }
    blockBitmap.UnlockBits(&smallData);
    source->UnlockBits(&sourceData);

    auto* g = toGraphics(gdiGraphics_);
    if (g == nullptr) {
        return;
    }
    const Gdiplus::GraphicsState saved = g->Save();
    g->SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
    g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    g->DrawImage(&blockBitmap, Gdiplus::RectF(dest.x, dest.y, dest.width, dest.height));
    g->Restore(saved);
}

void Painter::strokePolyline(const std::vector<Point>& points, const Color& color, float width, bool roundCaps)
{
    if (points.size() < 2 || color.transparent()) {
        return;
    }
    std::vector<Gdiplus::PointF> native;
    native.reserve(points.size());
    for (const Point& point : points) {
        native.emplace_back(point.x, point.y);
    }
    Gdiplus::Pen pen(toGdiplus(color), width);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    if (roundCaps) {
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
    }
    toGraphics(gdiGraphics_)->DrawLines(&pen, native.data(), static_cast<INT>(native.size()));
}

void Painter::fillPolygon(const std::vector<Point>& points, const Color& color)
{
    if (points.size() < 3 || color.transparent()) {
        return;
    }
    std::vector<Gdiplus::PointF> native;
    native.reserve(points.size());
    for (const Point& point : points) {
        native.emplace_back(point.x, point.y);
    }
    Gdiplus::SolidBrush brush(toGdiplus(color));
    toGraphics(gdiGraphics_)->FillPolygon(&brush, native.data(), static_cast<INT>(native.size()));
}

} // namespace ui