#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "base/color.h"
#include "base/geometry.h"
#include "base/text_range.h"

namespace ui {

class Image;

enum class FontWeight { Regular, Medium, SemiBold, Bold };
enum class TextAlign { Left, Center, Right };
enum class TextVAlign { Top, Middle, Bottom };

// Thin drawing facade over GDI+ used by every widget. It never owns the surface:
// the platform host creates a Graphics for one frame and hands it in as an opaque pointer.
class Painter {
public:
    Painter(void* nativeGraphics, float dpiScale);
    ~Painter();
    Painter(const Painter&) = delete;
    Painter& operator=(const Painter&) = delete;

    void save();
    void restore();
    void translate(float dx, float dy);
    void scale(float sx, float sy);
    void clipRect(const Rect& rect);
    void clipEllipse(const Rect& rect);
    void clear(const Color& color);

    void fillRect(const Rect& rect, const Color& color);
    void fillRoundRect(const Rect& rect, float radius, const Color& color);
    void fillRoundRectGradient(const Rect& rect, float radius, const Color& top, const Color& bottom);
    void strokeRoundRect(const Rect& rect, float radius, const Color& color, float width = 1.0f);
    void fillEllipse(const Rect& rect, const Color& color);
    void strokeEllipse(const Rect& rect, const Color& color, float width = 1.0f);
    // Angles in degrees; 0 is the 3 o'clock position and positive sweeps clockwise.
    void strokeArc(const Rect& rect, float startAngle, float sweepAngle, const Color& color, float width = 1.0f);
    void strokeLine(const Point& from, const Point& to, const Color& color, float width = 1.0f);

    void drawText(const std::wstring& text, const Rect& rect, const Color& color, float fontSize,
                  FontWeight weight = FontWeight::Regular, TextAlign align = TextAlign::Left,
                  TextVAlign valign = TextVAlign::Middle, bool ellipsis = true,
                  const std::wstring& fontFamily = std::wstring());
    // Rich-text drawing with optional italic/underline/strike font styles.
    void drawTextStyled(const std::wstring& text, const Rect& rect, const Color& color, float fontSize,
                        FontWeight weight, bool italic, bool underline, bool strike, TextAlign align = TextAlign::Left,
                        TextVAlign valign = TextVAlign::Middle, bool ellipsis = false,
                        const std::wstring& fontFamily = std::wstring());
    Size measureText(const std::wstring& text, float fontSize, FontWeight weight = FontWeight::Regular);
    // Draws text with highlighted character ranges (subtle background + brighter
    // foreground) while keeping the same baseline, alignment and clipping as drawText.
    void drawTextHighlighted(const std::wstring& text, const Rect& rect, const Color& color,
                             const Color& highlightColor, const Color& highlightBackground,
                             const std::vector<TextRange>& ranges, float fontSize,
                             FontWeight weight = FontWeight::Regular, TextAlign align = TextAlign::Left,
                             TextVAlign valign = TextVAlign::Middle);

    // svgPath is a 24x24 viewBox SVG path string; parsed once and cached.
    void drawIcon(const std::wstring& svgPath, const Rect& rect, const Color& color, float strokeWidth = 1.5f);
    // Draws a bitmap image scaled into rect; does nothing for an empty image.
    void drawImage(const std::shared_ptr<const Image>& image, const Rect& rect);
    // Draws sourcePixels (in image pixel coordinates) into dest (current painter coordinates).
    void drawImageRegion(const std::shared_ptr<const Image>& image, const Rect& sourcePixels, const Rect& dest,
                         bool smooth = true);
    // Pixelates sourcePixels into blocky destination cells sampled from the source image.
    void drawImagePixelated(const std::shared_ptr<const Image>& image, const Rect& sourcePixels, const Rect& dest,
                            int blockSize);
    void strokePolyline(const std::vector<Point>& points, const Color& color, float width, bool roundCaps = true);
    void fillPolygon(const std::vector<Point>& points, const Color& color);

    float dpiScale() const { return dpiScale_; }

private:
    void* gdiGraphics_ = nullptr;
    float dpiScale_ = 1.0f;
    std::uintptr_t stateStack_[64]{};
    int stateDepth_ = 0;
};

} // namespace ui