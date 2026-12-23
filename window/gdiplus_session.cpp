#include "window/gdiplus_session.h"

#include <windows.h>
#include <gdiplus.h>

#include "render/font_cache.h"
#include "render/icon_cache.h"

namespace ui::platform {

GdiplusSession::GdiplusSession()
{
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token = 0;
    ok_ = Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok;
    token_ = static_cast<std::uintptr_t>(token);
}

GdiplusSession::~GdiplusSession()
{
    if (!ok_) {
        return;
    }
    render::clearFontCache();
    render::clearIconCache();
    Gdiplus::GdiplusShutdown(static_cast<ULONG_PTR>(token_));
}

} // namespace ui::platform