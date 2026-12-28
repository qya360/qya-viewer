#include "render/font_cache.h"

#include <windows.h>
#include <gdiplus.h>

#include <map>
#include <memory>

namespace ui::render {
namespace {

struct MeasureContext {
    Gdiplus::Bitmap surface{ 8, 8, PixelFormat32bppARGB };
    Gdiplus::Graphics graphics{ &surface };
};

std::map<std::wstring, std::unique_ptr<Gdiplus::Font>>& fontStore()
{
    static std::map<std::wstring, std::unique_ptr<Gdiplus::Font>> store;
    return store;
}

std::unique_ptr<MeasureContext>& measureContext()
{
    static std::unique_ptr<MeasureContext> context;
    return context;
}

Gdiplus::Graphics& measureGraphics()
{
    auto& context = measureContext();
    if (!context) {
        context = std::make_unique<MeasureContext>();
    }
    return context->graphics;
}

} // namespace

void* fontStyled(const std::wstring& family, float pixelSize, bool bold, bool italic, bool underline, bool strike)
{
    const int style = (bold ? 1 : 0) | (italic ? 2 : 0) | (underline ? 4 : 0) | (strike ? 8 : 0);
    wchar_t key[160];
    swprintf_s(key, L"%ls|%.2f|%d", family.c_str(), pixelSize, style);
    auto& store = fontStore();
    auto it = store.find(key);
    if (it != store.end()) {
        return it->second.get();
    }
    INT gdipStyle = Gdiplus::FontStyleRegular;
    if (bold) gdipStyle |= Gdiplus::FontStyleBold;
    if (italic) gdipStyle |= Gdiplus::FontStyleItalic;
    if (underline) gdipStyle |= Gdiplus::FontStyleUnderline;
    if (strike) gdipStyle |= Gdiplus::FontStyleStrikeout;
    auto created = std::make_unique<Gdiplus::Font>(family.c_str(), pixelSize, gdipStyle, Gdiplus::UnitPixel);
    Gdiplus::Font* raw = created.get();
    store.emplace(key, std::move(created));
    return raw;
}

void* font(const std::wstring& family, float pixelSize, bool bold)
{
    return fontStyled(family, pixelSize, bold, false, false, false);
}

Size measureTextStyled(const std::wstring& family, float pixelSize, bool bold, bool italic, bool underline,
                       bool strike, const std::wstring& text)
{
    if (text.empty()) {
        return Size{ 0.0f, 0.0f };
    }
    auto* f = static_cast<Gdiplus::Font*>(fontStyled(family, pixelSize, bold, italic, underline, strike));
    Gdiplus::StringFormat format;
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
    Gdiplus::RectF layout(0.0f, 0.0f, 10000.0f, 10000.0f);
    Gdiplus::RectF bounds;
    measureGraphics().MeasureString(text.c_str(), static_cast<INT>(text.size()), f, layout, &format, &bounds);
    return Size{ bounds.Width, bounds.Height };
}

Size measureText(const std::wstring& family, float pixelSize, bool bold, const std::wstring& text)
{
    return measureTextStyled(family, pixelSize, bold, false, false, false, text);
}

void clearFontCache()
{
    fontStore().clear();
    measureContext().reset();
}

} // namespace ui::render