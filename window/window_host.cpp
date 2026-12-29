#include "window/window_host.h"

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <imm.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "base/page.h"
#include "window/popup_host.h"
#include "render/painter.h"

namespace ui::platform {
namespace {

constexpr UINT kMsgRepaint = WM_APP + 1;
constexpr UINT kMsgSyncHover = WM_APP + 2;
constexpr UINT_PTR kDesktopOwnerTimerId = 1;
constexpr UINT kDesktopOwnerTimerMs = 1500;
constexpr wchar_t kWindowClass[] = L"DesktopAssistantUiWindowHost";

// Show Desktop (Win+D) minimizes every top-level window except the shell's
// SHELLDLL_DefView.  A stay-on-bottom widget is therefore made an owned window
// of SHELLDLL_DefView, so Explorer treats it as part of the desktop instead of
// a normal application window.  The DefView can move between Progman and a
// WorkerW (and is recreated when Explorer restarts), so the owner is refreshed
// periodically rather than assuming one fixed shell window.
HWND findDesktopDefView()
{
    HWND found = nullptr;
    EnumWindows(
        [](HWND window, LPARAM param) -> BOOL {
            if (!IsWindowVisible(window)) {
                return TRUE;
            }
            wchar_t className[32] = {};
            if (GetClassNameW(window, className, 32) == 0) {
                return TRUE;
            }
            if (wcscmp(className, L"Progman") != 0 && wcscmp(className, L"WorkerW") != 0) {
                return TRUE;
            }
            const HWND defView = FindWindowExW(window, nullptr, L"SHELLDLL_DefView", nullptr);
            if (defView == nullptr) {
                return TRUE;
            }
            *reinterpret_cast<HWND*>(param) = defView;
            return FALSE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found;
}

float queryDpiScale(HWND hwnd)
{
    UINT dpi = 96;
    if (hwnd != nullptr) {
        dpi = GetDpiForWindow(hwnd);
    } else {
        dpi = GetDpiForSystem();
    }
    if (dpi == 0) {
        dpi = 96;
    }
    return static_cast<float>(dpi) / 96.0f;
}

std::wstring readImeString(HIMC context, DWORD flag)
{
    const LONG bytes = ImmGetCompositionStringW(context, flag, nullptr, 0);
    if (bytes <= 0) {
        return {};
    }
    std::wstring value(static_cast<std::size_t>(bytes) / sizeof(wchar_t), L'\0');
    ImmGetCompositionStringW(context, flag, value.data(), static_cast<DWORD>(bytes));
    return value;
}

} // namespace

struct WindowHost::Impl {
    WindowDesc desc;
    Page* root = nullptr;
    std::function<void(Painter&, const Rect&)> backdrop;
    std::function<bool(unsigned)> keyHook;
    std::function<void()> closedCallback;
    bool draggableEnabled = desc.draggable;
    std::function<void(Point)> movedCallback;
    std::function<bool(float, float)> hitTestFilter;
    std::function<bool(unsigned, std::uintptr_t, std::intptr_t)> messageHook;
    bool destroying = false;

    HWND hwnd = nullptr;
    float scale = 1.0f;
    int bmpW = 0;
    int bmpH = 0;
    std::unique_ptr<Gdiplus::Bitmap> surface;
    HDC memDc = nullptr;
    HBITMAP dib = nullptr;
    HGDIOBJ oldDib = nullptr;
    void* dibBits = nullptr;

    bool repaintPosted = false;
    bool damageFull = true;
    bool damageValid = false;
    float damageLeft = 0.0f;
    float damageTop = 0.0f;
    float damageRight = 0.0f;
    float damageBottom = 0.0f;
    bool dragging = false;
    bool dragMoved = false;
    POINT dragStartScreen{};
    POINT dragStartWindow{};
    bool trackingMouse = false;
    Point lastPointer{};
    HCURSOR appliedCursor = nullptr;
    bool cursorApplied = false;
    HCURSOR bigCrosshairCursor = nullptr;
    float bigCrosshairScale = 0.0f;

    ~Impl()
    {
        if (bigCrosshairCursor != nullptr) {
            DestroyCursor(bigCrosshairCursor);
            bigCrosshairCursor = nullptr;
        }
        destroySurface();
        if (memDc != nullptr) {
            DeleteDC(memDc);
            memDc = nullptr;
        }
    }

    HCURSOR bigCrosshair()
    {
        const float targetScale = scale > 0.0f ? scale : 1.0f;
        if (bigCrosshairCursor != nullptr && std::fabs(bigCrosshairScale - targetScale) < 0.001f) {
            return bigCrosshairCursor;
        }
        if (bigCrosshairCursor != nullptr) {
            DestroyCursor(bigCrosshairCursor);
            bigCrosshairCursor = nullptr;
        }
        const int arm = std::max(12, static_cast<int>(std::lround(18.0f * targetScale)));
        const int thickness = std::max(2, static_cast<int>(std::lround(2.0f * targetScale)));
        const int half = thickness / 2;
        const int size = std::max(32, arm * 2 + thickness + 4);
        const int centerX = size / 2;
        const int centerY = size / 2;

        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = size;
        info.bmiHeader.biHeight = -size;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HBITMAP color = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (color == nullptr || bits == nullptr) {
            if (color != nullptr) {
                DeleteObject(color);
            }
            return nullptr;
        }
        std::memset(bits, 0, static_cast<std::size_t>(size) * static_cast<std::size_t>(size) * 4);
        auto* pixels = static_cast<unsigned char*>(bits);
        auto setOpaque = [&](int x, int y) {
            if (x < 0 || y < 0 || x >= size || y >= size) {
                return;
            }
            auto* p = pixels + (static_cast<std::size_t>(y) * static_cast<std::size_t>(size) + static_cast<std::size_t>(x)) * 4;
            p[0] = 0;
            p[1] = 0;
            p[2] = 0;
            p[3] = 255;
        };
        for (int x = centerX - arm; x <= centerX + arm; ++x) {
            for (int y = centerY - half; y < centerY - half + thickness; ++y) {
                setOpaque(x, y);
            }
        }
        for (int y = centerY - arm; y <= centerY + arm; ++y) {
            for (int x = centerX - half; x < centerX - half + thickness; ++x) {
                setOpaque(x, y);
            }
        }

        const std::size_t maskStride = static_cast<std::size_t>((size + 15) / 16) * 2;
        std::vector<unsigned char> maskBits(maskStride * static_cast<std::size_t>(size), 0xFF);
        auto setTransparentMaskBit = [&](int x, int y) {
            if (x < 0 || y < 0 || x >= size || y >= size) {
                return;
            }
            const std::size_t offset = static_cast<std::size_t>(y) * maskStride + static_cast<std::size_t>(x) / 8;
            maskBits[offset] &= static_cast<unsigned char>(~(0x80u >> (x % 8)));
        };
        for (int x = centerX - arm; x <= centerX + arm; ++x) {
            for (int y = centerY - half; y < centerY - half + thickness; ++y) {
                setTransparentMaskBit(x, y);
            }
        }
        for (int y = centerY - arm; y <= centerY + arm; ++y) {
            for (int x = centerX - half; x < centerX - half + thickness; ++x) {
                setTransparentMaskBit(x, y);
            }
        }
        HBITMAP mask = CreateBitmap(size, size, 1, 1, maskBits.data());
        ICONINFO iconInfo{};
        iconInfo.fIcon = FALSE;
        iconInfo.xHotspot = static_cast<DWORD>(centerX);
        iconInfo.yHotspot = static_cast<DWORD>(centerY);
        iconInfo.hbmMask = mask;
        iconInfo.hbmColor = color;
        if (mask != nullptr) {
            bigCrosshairCursor = CreateIconIndirect(&iconInfo);
            DeleteObject(mask);
        }
        DeleteObject(color);
        bigCrosshairScale = targetScale;
        return bigCrosshairCursor;
    }

    void bindDesktopOwner()
    {
        if (hwnd == nullptr || !desc.stayOnBottom) {
            return;
        }
        const HWND defView = findDesktopDefView();
        if (defView == nullptr || GetWindow(hwnd, GW_OWNER) == defView) {
            return;
        }
        SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(defView));
        // Owner changes are cached by USER32 until the window is updated.
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }

    void destroySurface()
    {
        if (memDc != nullptr && oldDib != nullptr) {
            SelectObject(memDc, oldDib);
            oldDib = nullptr;
        }
        if (dib != nullptr) {
            DeleteObject(dib);
            dib = nullptr;
        }
        dibBits = nullptr;
        surface.reset();
        bmpW = 0;
        bmpH = 0;
    }

    bool ensureSurface()
    {
        const int wantedW = std::max(1, static_cast<int>(std::ceil((desc.width + desc.margin * 2.0f) * scale)));
        const int wantedH = std::max(1, static_cast<int>(std::ceil((desc.height + desc.margin * 2.0f) * scale)));
        if (surface && wantedW == bmpW && wantedH == bmpH) {
            return true;
        }
        destroySurface();
        damageFull = true;
        bmpW = wantedW;
        bmpH = wantedH;
        surface = std::make_unique<Gdiplus::Bitmap>(bmpW, bmpH, PixelFormat32bppARGB);
        if (surface->GetLastStatus() != Gdiplus::Ok) {
            surface.reset();
            return false;
        }
        if (memDc == nullptr) {
            memDc = CreateCompatibleDC(nullptr);
        }
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = bmpW;
        info.bmiHeader.biHeight = -bmpH;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        dib = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (dib == nullptr || bits == nullptr) {
            destroySurface();
            return false;
        }
        dibBits = bits;
        oldDib = SelectObject(memDc, dib);
        return true;
    }

    Point toLogical(LPARAM lParam) const
    {
        const int px = GET_X_LPARAM(lParam);
        const int py = GET_Y_LPARAM(lParam);
        return Point{ static_cast<float>(px) / scale - desc.margin, static_cast<float>(py) / scale - desc.margin };
    }

    Point position() const
    {
        RECT rect{};
        if (hwnd != nullptr) {
            GetWindowRect(hwnd, &rect);
        }
        return Point{ static_cast<float>(rect.left), static_cast<float>(rect.top) };
    }

    void updateCursor(const Point& logicalPos)
    {
        CursorShape shape = CursorShape::Arrow;
        if (root != nullptr) {
            shape = root->cursorAtPoint(logicalPos);
        }
        HCURSOR desired = nullptr;
        if (shape == CursorShape::Hidden) {
            desired = nullptr;
        } else if (shape == CursorShape::BigCrosshair) {
            if (HCURSOR custom = bigCrosshair()) {
                desired = custom;
            } else {
                desired = LoadCursorW(nullptr, IDC_CROSS);
            }
        } else {
            LPCWSTR id = IDC_ARROW;
            switch (shape) {
            case CursorShape::Hand:
                id = IDC_HAND;
                break;
            case CursorShape::IBeam:
                id = IDC_IBEAM;
                break;
            case CursorShape::SizeAll:
                id = IDC_SIZEALL;
                break;
            case CursorShape::Crosshair:
                id = IDC_CROSS;
                break;
            case CursorShape::SizeNWSE:
                id = IDC_SIZENWSE;
                break;
            case CursorShape::SizeNESW:
                id = IDC_SIZENESW;
                break;
            case CursorShape::SizeNS:
                id = IDC_SIZENS;
                break;
            case CursorShape::SizeWE:
                id = IDC_SIZEWE;
                break;
            case CursorShape::Arrow:
            default:
                id = IDC_ARROW;
                break;
            }
            desired = LoadCursorW(nullptr, id);
        }
        // Avoid re-setting the same cursor on every WM_SETCURSOR / WM_MOUSEMOVE pair:
        // redundant SetCursor calls on a layered full-screen overlay make the custom
        // crosshair flash against the default arrow.
        if (cursorApplied && desired == appliedCursor) {
            return;
        }
        cursorApplied = true;
        appliedCursor = desired;
        SetCursor(desired);
    }

    void drawHoverTooltip(Painter& painter, Page* page)
    {
        if (page == nullptr) {
            return;
        }
        Widget* hover = page->hoveredWidget();
        if (hover == nullptr || hover == page || !hover->effectivelyVisible()) {
            return;
        }
        const std::wstring* tipPtr = nullptr;
        for (Widget* owner = hover; owner != nullptr && owner != page; owner = owner->parent()) {
            if (!owner->tooltip().empty()) {
                tipPtr = &owner->tooltip();
                break;
            }
        }
        if (tipPtr == nullptr) {
            return;
        }
        const std::wstring& tip = *tipPtr;
        const float fontSize = 11.0f;
        const Size measured = painter.measureText(tip, fontSize, FontWeight::Regular);
        const float bubbleW = std::min(page->width() - 8.0f, measured.width + 16.0f);
        const float bubbleH = 24.0f;
        const Rect anchor = hover->absoluteBounds();
        float x = anchor.x + anchor.width * 0.5f - bubbleW * 0.5f;
        x = std::clamp(x, 4.0f, std::max(4.0f, page->width() - bubbleW - 4.0f));
        float y = anchor.y + anchor.height + 6.0f;
        if (anchor.y < 130.0f) {
            // Header / toolbar buttons: keep the tip above the control so it never covers the
            // editing surface right below the toolbar.
            y = anchor.y - bubbleH - 6.0f;
        }
        if (y + bubbleH > page->height() - 4.0f) {
            y = anchor.y - bubbleH - 6.0f;
        }
        y = std::clamp(y, 4.0f, std::max(4.0f, page->height() - bubbleH - 4.0f));
        const Rect bubble{ x, y, bubbleW, bubbleH };
        painter.fillRoundRect(bubble, 6.0f, Color::rgba(24, 30, 44, 242));
        painter.strokeRoundRect(Rect::fromLTRB(bubble.x + 0.5f, bubble.y + 0.5f, bubble.right() - 0.5f,
                                               bubble.bottom() - 0.5f),
                                6.0f, Color::rgba(255, 255, 255, 40), 1.0f);
        painter.drawText(tip, bubble, Color::rgb(244, 248, 255), fontSize, FontWeight::Regular, TextAlign::Center,
                         TextVAlign::Middle, true);
    }

    void paintNow()
    {
        if (hwnd == nullptr || !ensureSurface()) {
            return;
        }
        const bool full = damageFull || !damageValid;
        Gdiplus::Rect dirtyPx(0, 0, bmpW, bmpH);
        if (!full) {
            const float pad = 2.0f;
            const int x1 = std::clamp(static_cast<int>(std::floor((desc.margin + damageLeft - pad) * scale)), 0, bmpW);
            const int y1 = std::clamp(static_cast<int>(std::floor((desc.margin + damageTop - pad) * scale)), 0, bmpH);
            const int x2 = std::clamp(static_cast<int>(std::ceil((desc.margin + damageRight + pad) * scale)), 0, bmpW);
            const int y2 = std::clamp(static_cast<int>(std::ceil((desc.margin + damageBottom + pad) * scale)), 0, bmpH);
            if (x2 <= x1 || y2 <= y1) {
                damageValid = false;
                damageFull = false;
                return;
            }
            dirtyPx = Gdiplus::Rect(x1, y1, x2 - x1, y2 - y1);
        }
        {
            Gdiplus::Graphics g(surface.get());
            if (full) {
                g.Clear(Gdiplus::Color(0, 0, 0, 0));
            } else {
                // Repaint only the damaged pixels; keep the rest of the retained surface.
                Gdiplus::GraphicsState state = g.Save();
                g.SetClip(dirtyPx);
                g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
                Gdiplus::SolidBrush clearBrush(Gdiplus::Color(0, 0, 0, 0));
                g.FillRectangle(&clearBrush, dirtyPx);
                g.Restore(state);
                g.SetClip(dirtyPx);
            }
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            g.ScaleTransform(scale, scale);
            g.TranslateTransform(desc.margin, desc.margin);
            Painter painter(&g, scale);
            if (backdrop) {
                backdrop(painter, Rect{ 0.0f, 0.0f, desc.width, desc.height });
            }
            if (root != nullptr) {
                root->setPaintDamage(full ? Rect{} : Rect{ damageLeft, damageTop, damageRight - damageLeft,
                                                           damageBottom - damageTop });
                root->paint(painter);
                if (auto* page = dynamic_cast<Page*>(root)) {
                    drawHoverTooltip(painter, page);
                }
            }
            g.Flush();
        }
        // Commit the whole layered surface. Partial UpdateLayeredWindowIndirect
        // with prcDirty reported success but left stale pixels behind after
        // hover/layout damage, so a full commit is the reliable path.
        present();
        damageValid = false;
        damageFull = false;
    }

    void present()
    {
        if (hwnd == nullptr || !surface || dibBits == nullptr) {
            return;
        }
        Gdiplus::Rect area(0, 0, bmpW, bmpH);
        Gdiplus::BitmapData data{};
        if (surface->LockBits(&area, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
            return;
        }
        const BYTE* src = static_cast<const BYTE*>(data.Scan0);
        BYTE* dst = static_cast<BYTE*>(dibBits);
        for (int y = 0; y < bmpH; ++y) {
            const BYTE* s = src + static_cast<size_t>(y) * static_cast<size_t>(data.Stride);
            BYTE* d = dst + static_cast<size_t>(y) * static_cast<size_t>(bmpW) * 4u;
            for (int x = 0; x < bmpW; ++x) {
                const BYTE alpha = s[3];
                d[0] = static_cast<BYTE>(s[0] * alpha / 255);
                d[1] = static_cast<BYTE>(s[1] * alpha / 255);
                d[2] = static_cast<BYTE>(s[2] * alpha / 255);
                d[3] = alpha;
                s += 4;
                d += 4;
            }
        }
        surface->UnlockBits(&data);

        HDC screen = GetDC(nullptr);
        POINT srcPoint{ 0, 0 };
        SIZE size{ bmpW, bmpH };
        BLENDFUNCTION blend{};
        blend.BlendOp = AC_SRC_OVER;
        blend.SourceConstantAlpha = 255;
        blend.AlphaFormat = AC_SRC_ALPHA;
        UpdateLayeredWindow(hwnd, screen, nullptr, &size, memDc, &srcPoint, 0, &blend, ULW_ALPHA);
        ReleaseDC(nullptr, screen);
    }

    void requestRepaint(const Rect& damage)
    {
        if (hwnd == nullptr) {
            return;
        }
        if (damage.width <= 0.0f || damage.height <= 0.0f) {
            damageFull = true;
        } else if (!damageFull) {
            const float x1 = std::clamp(damage.x, 0.0f, desc.width);
            const float y1 = std::clamp(damage.y, 0.0f, desc.height);
            const float x2 = std::clamp(damage.x + damage.width, 0.0f, desc.width);
            const float y2 = std::clamp(damage.y + damage.height, 0.0f, desc.height);
            if (x2 <= x1 || y2 <= y1) {
                return;
            }
            if (!damageValid) {
                damageLeft = x1;
                damageTop = y1;
                damageRight = x2;
                damageBottom = y2;
                damageValid = true;
            } else {
                damageLeft = std::min(damageLeft, x1);
                damageTop = std::min(damageTop, y1);
                damageRight = std::max(damageRight, x2);
                damageBottom = std::max(damageBottom, y2);
            }
        }
        if (repaintPosted) {
            return;
        }
        repaintPosted = true;
        if (PostMessageW(hwnd, kMsgRepaint, 0, 0) == FALSE) {
            repaintPosted = false;
        }
    }

    void postHoverSync()
    {
        if (hwnd != nullptr) {
            PostMessageW(hwnd, kMsgSyncHover, 0, 0);
        }
    }

    // Widgets move or disappear after clicks/resizes/popups without a WM_MOUSEMOVE.
    // Re-evaluate hover from the real cursor position so nothing stays highlighted.
    void syncHoverWithCursor()
    {
        if (hwnd == nullptr || root == nullptr || !IsWindowVisible(hwnd)) {
            return;
        }
        POINT cursor{};
        if (!GetCursorPos(&cursor)) {
            root->pointerLeave();
            return;
        }
        RECT windowRect{};
        GetWindowRect(hwnd, &windowRect);
        const bool insideWindow = cursor.x >= windowRect.left && cursor.x < windowRect.right &&
                                  cursor.y >= windowRect.top && cursor.y < windowRect.bottom;
        const HWND under = WindowFromPoint(cursor);
        if (!insideWindow || (under != nullptr && under != hwnd)) {
            root->pointerLeave();
            trackingMouse = false;
            return;
        }
        POINT client = cursor;
        ScreenToClient(hwnd, &client);
        const Point p{ static_cast<float>(client.x) / scale - desc.margin,
                       static_cast<float>(client.y) / scale - desc.margin };
        if (p.x < 0.0f || p.y < 0.0f || p.x > desc.width || p.y > desc.height) {
            root->pointerLeave();
            trackingMouse = false;
            return;
        }
        // Re-arm TME_LEAVE every sync: a preceding resize/move can drop the
        // one-shot leave registration while the cursor stays over the window.
        TRACKMOUSEEVENT track{};
        track.cbSize = sizeof(track);
        track.dwFlags = TME_LEAVE;
        track.hwndTrack = hwnd;
        TrackMouseEvent(&track);
        trackingMouse = true;
        lastPointer = p;
        root->pointerMove(p);
        updateCursor(p);
    }

    void clampToWorkArea()
    {
        if (hwnd == nullptr) {
            return;
        }
        RECT rect{};
        GetWindowRect(hwnd, &rect);
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        HMONITOR handle = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        if (handle == nullptr || GetMonitorInfoW(handle, &monitor) == FALSE) {
            return;
        }
        const RECT& work = monitor.rcWork;
        const int marginPx = static_cast<int>(std::lround(desc.margin * scale));
        const int width = rect.right - rect.left;
        const int height = rect.bottom - rect.top;
        int x = rect.left;
        int y = rect.top;
        if (x + marginPx + (width - marginPx * 2) > work.right) {
            x = work.right - (width - marginPx) + marginPx - marginPx;
        }
        if (y + marginPx + (height - marginPx * 2) > work.bottom) {
            y = work.bottom - (height - marginPx);
        }
        if (x < work.left - marginPx) {
            x = work.left - marginPx;
        }
        if (y < work.top - marginPx) {
            y = work.top - marginPx;
        }
        if (x != rect.left || y != rect.top) {
            SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }

    void snapToWorkArea()
    {
        if (hwnd == nullptr) {
            return;
        }
        RECT rect{};
        GetWindowRect(hwnd, &rect);
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        HMONITOR handle = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        if (handle == nullptr || GetMonitorInfoW(handle, &monitor) == FALSE) {
            return;
        }
        const RECT& work = monitor.rcWork;
        const int threshold = static_cast<int>(std::lround(desc.snapThreshold * scale));
        const int inset = static_cast<int>(std::lround(desc.snapInset * scale));
        const int marginPx = static_cast<int>(std::lround(desc.margin * scale));
        // Snap the visible panel (window rect minus its transparent margin), not the
        // invisible shadow box, so the glass edge sits a consistent inset from the edge.
        const int left = rect.left + marginPx;
        const int top = rect.top + marginPx;
        const int right = rect.right - marginPx;
        const int bottom = rect.bottom - marginPx;
        int newLeft = left;
        int newTop = top;
        if (std::abs(left - work.left) <= threshold) {
            newLeft = work.left + inset;
        } else if (std::abs(right - work.right) <= threshold) {
            newLeft = work.right - inset - (right - left);
        }
        if (std::abs(top - work.top) <= threshold) {
            newTop = work.top + inset;
        } else if (std::abs(bottom - work.bottom) <= threshold) {
            newTop = work.bottom - inset - (bottom - top);
        }
        if (newLeft != left || newTop != top) {
            SetWindowPos(hwnd, nullptr, newLeft - marginPx, newTop - marginPx, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }

    void syncRootBounds()
    {
        if (root == nullptr) {
            return;
        }
        root->setBounds(Rect{ 0.0f, 0.0f, desc.width, desc.height });
        root->applyLayout();
    }

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        Impl* impl = reinterpret_cast<Impl*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            impl = static_cast<Impl*>(cs->lpCreateParams);
            if (impl != nullptr) {
                impl->hwnd = hwnd;
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(impl));
            }
        }
        if (impl == nullptr) {
            return DefWindowProcW(hwnd, message, wParam, lParam);
        }
        return impl->handleMessage(message, wParam, lParam);
    }

    // Caret geometry of the focused text widget, converted from page-local logical pixels
// to physical client coordinates (what IMM32 expects).
    bool caretClientRect(float& x, float& y, float& lineHeight) const
    {
        if (root == nullptr) {
            return false;
        }
        Rect caret{};
        if (!root->focusedCaretRect(caret)) {
            return false;
        }
        x = (caret.x + desc.margin) * scale;
        y = (caret.y + desc.margin) * scale;
        lineHeight = caret.height * scale;
        return true;
    }

    void positionImeWindow()
    {
        if (hwnd == nullptr) {
            return;
        }
        float x = 0.0f;
        float y = 0.0f;
        float lineHeight = 0.0f;
        if (!caretClientRect(x, y, lineHeight)) {
            return;
        }
        HIMC context = ImmGetContext(hwnd);
        if (context == nullptr) {
            return;
        }
        COMPOSITIONFORM form{};
        form.dwStyle = CFS_POINT;
        form.ptCurrentPos.x = static_cast<LONG>(std::lround(x));
        form.ptCurrentPos.y = static_cast<LONG>(std::lround(y + lineHeight));
        ImmSetCompositionWindow(context, &form);
        ImmReleaseContext(hwnd, context);
    }

    LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (messageHook && messageHook(message, static_cast<std::uintptr_t>(wParam), static_cast<std::intptr_t>(lParam))) {
            return 0;
        }
        switch (message) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
            paintNow();
            return 0;
        }
        case kMsgRepaint:
            repaintPosted = false;
            paintNow();
            return 0;
        case WM_WINDOWPOSCHANGING: {
            if (desc.stayOnBottom) {
                auto* pos = reinterpret_cast<WINDOWPOS*>(lParam);
                if (pos != nullptr && (pos->flags & SWP_NOZORDER) == 0) {
                    pos->hwndInsertAfter = HWND_BOTTOM;
                }
            }
            break;
        }
        case WM_TIMER:
            if (wParam == kDesktopOwnerTimerId && desc.stayOnBottom) {
                bindDesktopOwner();
                return 0;
            }
            break;
        case kMsgSyncHover:
            syncHoverWithCursor();
            return 0;
        case WM_NCHITTEST: {
            if (hitTestFilter) {
                POINT screen{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                POINT client = screen;
                ScreenToClient(hwnd, &client);
                const float lx = static_cast<float>(client.x) / scale - desc.margin;
                const float ly = static_cast<float>(client.y) / scale - desc.margin;
                return hitTestFilter(lx, ly) ? HTCLIENT : HTTRANSPARENT;
            }
            break;
        }
        case WM_MOUSEACTIVATE:
            if (desc.noActivate) {
                return MA_NOACTIVATE;
            }
            break;
        case WM_ACTIVATE:
            cursorApplied = false;
            if (LOWORD(wParam) == WA_INACTIVE) {
                if (root != nullptr) {
                    root->pointerLeave();
                }
                trackingMouse = false;
                if (desc.dismissOnDeactivate) {
                    DestroyWindow(hwnd);
                    return 0;
                }
            } else if (desc.stayOnBottom) {
                SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            } else if (desc.topMost) {
                // External launchers may temporarily drop topmost so their window can
                // surface; re-assert it as soon as the user returns to this window.
                SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
            break;
        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                POINT cursor{};
                Point p = lastPointer;
                if (GetCursorPos(&cursor) && ScreenToClient(hwnd, &cursor)) {
                    p = Point{ static_cast<float>(cursor.x) / scale - desc.margin,
                               static_cast<float>(cursor.y) / scale - desc.margin };
                    lastPointer = p;
                }
                updateCursor(p);
                return TRUE;
            }
            break;
        case WM_MOUSEMOVE: {
            if (dragging) {
                POINT cursor{};
                GetCursorPos(&cursor);
                const int dx = cursor.x - dragStartScreen.x;
                const int dy = cursor.y - dragStartScreen.y;
                if (!dragMoved) {
                    const int threshold = std::max(3, GetSystemMetrics(SM_CXDRAG));
                    if (std::abs(dx) < threshold && std::abs(dy) < threshold) {
                        return 0;
                    }
                    dragMoved = true;
                }
                SetWindowPos(hwnd, nullptr, dragStartWindow.x + dx, dragStartWindow.y + dy, 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            if (!trackingMouse) {
                TRACKMOUSEEVENT track{};
                track.cbSize = sizeof(track);
                track.dwFlags = TME_LEAVE;
                track.hwndTrack = hwnd;
                TrackMouseEvent(&track);
                trackingMouse = true;
            }
            const Point p = toLogical(lParam);
            lastPointer = p;
            if (root != nullptr) {
                root->pointerMove(p);
            }
            updateCursor(p);
            return 0;
        }
        case WM_MOUSELEAVE:
            trackingMouse = false;
            cursorApplied = false;
            if (root != nullptr) {
                root->pointerLeave();
            }
            return 0;
        case WM_LBUTTONDOWN: {
            {
                POINT screen{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                ClientToScreen(hwnd, &screen);
                PopupHost::notifyPointerDown(hwnd, screen.x, screen.y);
            }
            if (!desc.noActivate) {
                SetFocus(hwnd);
            }
            const Point p = toLogical(lParam);
            lastPointer = p;
            bool handled = false;
            if (root != nullptr) {
                handled = root->pointerDown(p, MouseButton::Left);
            }
            SetCapture(hwnd);
            if (desc.stayOnBottom) {
                // A desktop widget must stay behind ordinary app windows even while clicked.
                SetWindowPos(hwnd, HWND_BOTTOM, 0, 0, 0, 0,
                             SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
            if (!handled && draggableEnabled) {
                // Defer the drag until the pointer actually moves past the system drag
                // threshold; a press-and-release without movement stays a normal click.
                dragging = true;
                dragMoved = false;
                GetCursorPos(&dragStartScreen);
                RECT rect{};
                GetWindowRect(hwnd, &rect);
                dragStartWindow = POINT{ rect.left, rect.top };
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            const HWND self = hwnd;
            const Point p = toLogical(lParam);
            lastPointer = p;
            if (dragging) {
                dragging = false;
                const bool moved = dragMoved;
                dragMoved = false;
                if (moved) {
                    if (desc.snapToWorkArea) {
                        snapToWorkArea();
                    }
                    clampToWorkArea();
                    if (movedCallback) {
                        movedCallback(position());
                    }
                    if (root != nullptr) {
                        root->cancelPress();
                    }
                    if (IsWindow(self)) {
                        PostMessageW(self, kMsgSyncHover, 0, 0);
                    }
                } else if (root != nullptr) {
                    // Stationary press: deliver the click normally.
                    root->pointerUp(p, MouseButton::Left);
                    if (IsWindow(self)) {
                        PostMessageW(self, kMsgSyncHover, 0, 0);
                    }
                }
            } else if (root != nullptr) {
                root->pointerUp(p, MouseButton::Left);
                // Posting rather than calling synchronously avoids touching a page that
                // its own click handler may have just closed.
                if (IsWindow(self)) {
                    PostMessageW(self, kMsgSyncHover, 0, 0);
                }
            }
            if (GetCapture() == self) {
                ReleaseCapture();
            }
            return 0;
        }
        case WM_LBUTTONDBLCLK: {
            const Point p = toLogical(lParam);
            if (root != nullptr) {
                root->pointerDoubleClick(p);
            }
            return 0;
        }
        case WM_RBUTTONDOWN: {
            {
                POINT screen{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                ClientToScreen(hwnd, &screen);
                PopupHost::notifyPointerDown(hwnd, screen.x, screen.y);
            }
            const Point p = toLogical(lParam);
            if (root != nullptr) {
                root->pointerDown(p, MouseButton::Right);
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            const Point p = toLogical(lParam);
            if (root != nullptr) {
                root->pointerUp(p, MouseButton::Right);
            }
            return 0;
        }
        case WM_MOUSEWHEEL: {
            POINT cursor{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(hwnd, &cursor);
            const Point p{ static_cast<float>(cursor.x) / scale - desc.margin,
                           static_cast<float>(cursor.y) / scale - desc.margin };
            if (root != nullptr) {
                root->wheel(p, GET_WHEEL_DELTA_WPARAM(wParam));
            }
            return 0;
        }
        case WM_IME_STARTCOMPOSITION:
            positionImeWindow();
            break;
        case WM_IME_REQUEST: {
            // Modern IMEs ask where the caret is while composing, so their composition/candidate
            // UI anchors to the control instead of falling back to the screen bottom.
            float x = 0.0f;
            float y = 0.0f;
            float lineHeight = 0.0f;
            if (caretClientRect(x, y, lineHeight)) {
                if (wParam == IMR_QUERYCHARPOSITION && lParam != 0) {
                    // IMECHARPOSITION uses screen coordinates.
                    auto* info = reinterpret_cast<IMECHARPOSITION*>(lParam);
                    POINT point{ static_cast<LONG>(std::lround(x)), static_cast<LONG>(std::lround(y)) };
                    ClientToScreen(hwnd, &point);
                    info->pt = point;
                    info->cLineHeight = static_cast<UINT>(std::max(1L, std::lround(lineHeight)));
                    RECT client{};
                    GetClientRect(hwnd, &client);
                    POINT topLeft{ client.left, client.top };
                    POINT bottomRight{ client.right, client.bottom };
                    ClientToScreen(hwnd, &topLeft);
                    ClientToScreen(hwnd, &bottomRight);
                    info->rcDocument = RECT{ topLeft.x, topLeft.y, bottomRight.x, bottomRight.y };
                    return TRUE;
                }
                if (wParam == IMR_COMPOSITIONWINDOW && lParam != 0) {
                    auto* form = reinterpret_cast<COMPOSITIONFORM*>(lParam);
                    form->dwStyle = CFS_POINT;
                    form->ptCurrentPos.x = static_cast<LONG>(std::lround(x));
                    form->ptCurrentPos.y = static_cast<LONG>(std::lround(y + lineHeight));
                    return TRUE;
                }
                if (wParam == IMR_CANDIDATEWINDOW && lParam != 0) {
                    auto* candidate = reinterpret_cast<CANDIDATEFORM*>(lParam);
                    if (candidate->dwIndex == 0) {
                        candidate->dwStyle = CFS_CANDIDATEPOS;
                        candidate->ptCurrentPos.x = static_cast<LONG>(std::lround(x));
                        candidate->ptCurrentPos.y = static_cast<LONG>(std::lround(y + lineHeight));
                        return TRUE;
                    }
                }
            }
            break;
        }
        case WM_IME_COMPOSITION: {
            HIMC context = ImmGetContext(hwnd);
            if (context != nullptr && root != nullptr) {
                const DWORD flags = static_cast<DWORD>(lParam);
                std::wstring composition;
                std::wstring result;
                if ((flags & GCS_COMPSTR) != 0) {
                    composition = readImeString(context, GCS_COMPSTR);
                }
                if ((flags & GCS_RESULTSTR) != 0) {
                    result = readImeString(context, GCS_RESULTSTR);
                }
                ImmReleaseContext(hwnd, context);
                if (!result.empty()) {
                    root->imeCommit(result);
                }
                if ((flags & GCS_COMPSTR) != 0) {
                    root->imeComposition(composition);
                } else if ((flags & GCS_RESULTSTR) != 0) {
                    root->imeComposition(L"");
                }
            }
            return 0;
        }
        case WM_IME_ENDCOMPOSITION:
            if (root != nullptr) {
                root->imeEnd();
            }
            return 0;
        case WM_IME_CHAR:
            if (root != nullptr) {
                root->keyChar(static_cast<wchar_t>(wParam));
            }
            return 0;
        case WM_KEYDOWN: {
            const unsigned key = static_cast<unsigned>(wParam);
            if (keyHook && keyHook(key)) {
                return 0;
            }
            const bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            const bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
            if (root != nullptr) {
                root->keyDown(key, ctrl, shift, alt);
            }
            return 0;
        }
        case WM_CHAR: {
            if (root != nullptr) {
                root->keyChar(static_cast<wchar_t>(wParam));
            }
            return 0;
        }
        case WM_DPICHANGED: {
            scale = static_cast<float>(HIWORD(wParam)) / 96.0f;
            if (scale <= 0.0f) {
                scale = 1.0f;
            }
            RECT* suggested = reinterpret_cast<RECT*>(lParam);
            if (suggested != nullptr) {
                SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                             suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
            }
            destroySurface();
            syncRootBounds();
            paintNow();
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY: {
            const HWND dying = hwnd;
            hwnd = nullptr;
            KillTimer(dying, kDesktopOwnerTimerId);
            if (desc.quitOnDestroy) {
                PostQuitMessage(0);
            }
            if (!destroying && closedCallback) {
                destroying = true;
                closedCallback();
                destroying = false;
            }
            return 0;
        }
        default:
            break;
        }
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
};

WindowHost::WindowHost(const WindowDesc& desc) : impl_(std::make_unique<Impl>())
{
    impl_->desc = desc;
    impl_->draggableEnabled = desc.draggable;
}

WindowHost::~WindowHost()
{
    if (impl_ && impl_->hwnd != nullptr) {
        impl_->closedCallback = nullptr;
        HWND hwnd = impl_->hwnd;
        impl_->hwnd = nullptr;
        DestroyWindow(hwnd);
    }
}

void WindowHost::setRoot(Page* root)
{
    impl_->root = root;
    if (root != nullptr) {
        root->setInvalidateHandler([this](const Rect& damage) { impl_->requestRepaint(damage); });
        Impl* impl = impl_.get();
        root->setScreenLocator([impl](const Rect& local) {
            const Point pos = impl->position();
            const float s = impl->scale;
            const float m = impl->desc.margin;
            Page::ScreenAnchor anchor;
            anchor.rect = Rect{ pos.x / s + m + local.x, pos.y / s + m + local.y, local.width, local.height };
            anchor.scale = s;
            return anchor;
        });
        if (impl_->hwnd != nullptr) {
            impl_->syncRootBounds();
        }
    }
}

void WindowHost::setBackdrop(std::function<void(Painter&, const Rect&)> backdrop)
{
    impl_->backdrop = std::move(backdrop);
}

void WindowHost::setKeyHook(std::function<bool(unsigned key)> hook)
{
    impl_->keyHook = std::move(hook);
}

void WindowHost::setOnClosed(std::function<void()> callback)
{
    impl_->closedCallback = std::move(callback);
}

void WindowHost::setOnMoved(std::function<void(Point)> callback)
{
    impl_->movedCallback = std::move(callback);
}

void WindowHost::setHitTestFilter(std::function<bool(float, float)> filter)
{
    impl_->hitTestFilter = std::move(filter);
}

void WindowHost::setDraggable(bool draggable)
{
    impl_->draggableEnabled = draggable;
}

void WindowHost::setMessageHook(std::function<bool(unsigned, std::uintptr_t, std::intptr_t)> hook)
{
    impl_->messageHook = std::move(hook);
}

void WindowHost::setImeEnabled(bool enabled)
{
    if (impl_ == nullptr || impl_->hwnd == nullptr) {
        return;
    }
    ImmAssociateContextEx(impl_->hwnd, nullptr, enabled ? IACE_DEFAULT : 0);
}

bool WindowHost::create()
{
    if (impl_->hwnd != nullptr) {
        return true;
    }
    HINSTANCE instance = GetModuleHandleW(nullptr);
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        wc.lpfnWndProc = &Impl::wndProc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kWindowClass;
        if (RegisterClassExW(&wc) == 0) {
            return false;
        }
        registered = true;
    }

    impl_->scale = queryDpiScale(nullptr);
    const int physicalW = std::max(1, static_cast<int>(std::ceil((impl_->desc.width + impl_->desc.margin * 2.0f) * impl_->scale)));
    const int physicalH = std::max(1, static_cast<int>(std::ceil((impl_->desc.height + impl_->desc.margin * 2.0f) * impl_->scale)));

    DWORD exStyle = WS_EX_LAYERED;
    if (impl_->desc.topMost) {
        exStyle |= WS_EX_TOPMOST;
    }
    if (impl_->desc.noActivate) {
        exStyle |= WS_EX_NOACTIVATE;
    }
    if (impl_->desc.toolWindow) {
        exStyle |= WS_EX_TOOLWINDOW;
    }

    HWND hwnd = CreateWindowExW(exStyle, kWindowClass, impl_->desc.title.c_str(), WS_POPUP, 0, 0, physicalW, physicalH,
                                nullptr, nullptr, instance, impl_.get());
    if (hwnd == nullptr) {
        return false;
    }
    impl_->hwnd = hwnd;
    if (impl_->desc.stayOnBottom) {
        // Keep the desktop widget opaque while Aero Peek (Win+,) fades normal
        // application windows to glass sheets.
        BOOL excludedFromPeek = TRUE;
        DwmSetWindowAttribute(hwnd, 12 /* DWMWA_EXCLUDED_FROM_PEEK */, &excludedFromPeek,
                              sizeof(excludedFromPeek));
        impl_->bindDesktopOwner();
        SetTimer(hwnd, kDesktopOwnerTimerId, kDesktopOwnerTimerMs, nullptr);
    }
    impl_->syncRootBounds();
    return true;
}

void WindowHost::show()
{
    if (impl_->hwnd == nullptr) {
        return;
    }
    if (impl_->desc.stayOnBottom) {
        impl_->bindDesktopOwner();
        ShowWindow(impl_->hwnd, SW_SHOWNOACTIVATE);
        SetWindowPos(impl_->hwnd, HWND_BOTTOM, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        impl_->damageFull = true;
        impl_->paintNow();
        impl_->trackingMouse = false;
        impl_->postHoverSync();
        return;
    }
    if (impl_->desc.noActivate) {
        ShowWindow(impl_->hwnd, SW_SHOWNOACTIVATE);
    } else {
        ShowWindow(impl_->hwnd, SW_SHOWNORMAL);
        // The shell's "show desktop" (Win+D) puts WorkerW/Progman on top of the normal band.
        // Feature windows opened while the desktop is foreground must join the topmost band,
        // otherwise they are created behind the desktop icons and appear not to open.
        const HWND foreground = GetForegroundWindow();
        wchar_t fgClass[32] = {};
        if (foreground != nullptr) {
            GetClassNameW(foreground, fgClass, 32);
        }
        const bool desktopForeground = wcscmp(fgClass, L"WorkerW") == 0 || wcscmp(fgClass, L"Progman") == 0;
        // Raise into the topmost band first so the window is always visible even when the shell
// denies foreground activation (e.g. shown from a non-activating panel over another app).
        // It is demoted back to the normal band below once it actually owns the foreground.
        SetWindowPos(impl_->hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        // A background process may be denied foreground activation by the shell. Attach to the
        // current foreground thread so feature/overlay windows always receive keyboard input.
        const DWORD foregroundThread = foreground != nullptr ? GetWindowThreadProcessId(foreground, nullptr) : 0;
        const DWORD currentThread = GetCurrentThreadId();
        const bool attached = foregroundThread != 0 && foregroundThread != currentThread &&
                              AttachThreadInput(currentThread, foregroundThread, TRUE) != FALSE;
        SetForegroundWindow(impl_->hwnd);
        SetFocus(impl_->hwnd);
        if (attached) {
            AttachThreadInput(currentThread, foregroundThread, FALSE);
        }
        if (!desktopForeground && !impl_->desc.topMost && GetForegroundWindow() == impl_->hwnd) {
            SetWindowPos(impl_->hwnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    impl_->damageFull = true;
    impl_->paintNow();
    impl_->trackingMouse = false;
    impl_->postHoverSync();
}

void WindowHost::activate()
{
    if (impl_->hwnd == nullptr) {
        return;
    }
    if (IsIconic(impl_->hwnd)) {
        ShowWindow(impl_->hwnd, SW_RESTORE);
    }
    show();
}

void WindowHost::hide()
{
    if (impl_->hwnd != nullptr) {
        ShowWindow(impl_->hwnd, SW_HIDE);
    }
}

void WindowHost::close()
{
    if (impl_->hwnd != nullptr) {
        SendMessageW(impl_->hwnd, WM_CLOSE, 0, 0);
    }
}

void WindowHost::moveTo(float x, float y)
{
    if (impl_->hwnd == nullptr) {
        return;
    }
    SetWindowPos(impl_->hwnd, nullptr, static_cast<int>(x), static_cast<int>(y), 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

Point WindowHost::position() const
{
    return impl_->position();
}

void WindowHost::resize(float logicalWidth, float logicalHeight)
{
    impl_->desc.width = logicalWidth;
    impl_->desc.height = logicalHeight;
    if (impl_->hwnd == nullptr) {
        return;
    }
    const int physicalW = std::max(1, static_cast<int>(std::ceil((logicalWidth + impl_->desc.margin * 2.0f) * impl_->scale)));
    const int physicalH = std::max(1, static_cast<int>(std::ceil((logicalHeight + impl_->desc.margin * 2.0f) * impl_->scale)));
    SetWindowPos(impl_->hwnd, nullptr, 0, 0, physicalW, physicalH, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    impl_->clampToWorkArea();
    impl_->destroySurface();
    impl_->syncRootBounds();
    impl_->paintNow();
    impl_->trackingMouse = false;
    impl_->postHoverSync();
}

void WindowHost::requestRepaint()
{
    impl_->requestRepaint(Rect{});
}

void* WindowHost::nativeHandle() const
{
    return impl_->hwnd;
}

float WindowHost::dpiScale() const
{
    return impl_->scale;
}

} // namespace ui::platform