#include "window/popup_host.h"

#include <windows.h>

#include <algorithm>
#include <utility>
#include <vector>

#include "base/event.h"
#include "base/page.h"
#include "window/window_host.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui::platform {

namespace {
std::vector<PopupHost*>& openPopups()
{
    static std::vector<PopupHost*> popups;
    return popups;
}
} // namespace

PopupHost::PopupHost() = default;

PopupHost::~PopupHost()
{
    auto& popups = openPopups();
    popups.erase(std::remove(popups.begin(), popups.end(), this), popups.end());
    if (host_) {
        host_->setOnClosed(nullptr);
        host_.reset();
    }
}

void PopupHost::notifyPointerDown(void* sourceWindow, int screenX, int screenY)
{
    const std::vector<PopupHost*> popups = openPopups();
    for (PopupHost* popup : popups) {
        if (popup != nullptr) {
            popup->dismissIfOutside(sourceWindow, screenX, screenY);
        }
    }
}

void PopupHost::dismissIfOutside(void* sourceWindow, int screenX, int screenY)
{
    if (!open_ || !host_ || host_->nativeHandle() == nullptr) {
        return;
    }
    if (sourceWindow == host_->nativeHandle()) {
        return;
    }
    RECT rect{};
    GetWindowRect(static_cast<HWND>(host_->nativeHandle()), &rect);
    const POINT point{ screenX, screenY };
    if (PtInRect(&rect, point) == FALSE) {
        close();
    }
}

void PopupHost::setOnClosed(std::function<void()> callback)
{
    onClosed_ = std::move(callback);
}

bool PopupHost::open(Page* content, const Rect& anchor, float scale, HorizontalAlign align, float gap,
                     bool draggable)
{
    if (content == nullptr || scale <= 0.0f) {
        return false;
    }
    if (host_) {
        watchTimer_.stop();
        host_->setOnClosed(nullptr);
        if (host_->nativeHandle() != nullptr) {
            host_->close();
        }
        host_.reset();
    }
    open_ = false;
    watchArmed_ = false;
    watchHadFocus_ = false;
    {
        auto& popups = openPopups();
        popups.erase(std::remove(popups.begin(), popups.end(), this), popups.end());
    }

    const Size pref = content->preferredSize();
    const float width = std::max(16.0f, pref.width);
    const float height = std::max(16.0f, pref.height);

    WindowDesc desc;
    desc.width = width;
    desc.height = height;
    desc.margin = 0.0f;
    desc.topMost = true;
    desc.noActivate = false;
    desc.toolWindow = true;
    desc.draggable = draggable;
    desc.quitOnDestroy = false;
    desc.dismissOnDeactivate = true;
    desc.title.clear();

    host_ = std::make_unique<WindowHost>(desc);
    host_->setBackdrop([](Painter& painter, const Rect& rect) {
        const theme::Tokens& t = theme::tokens();
        painter.fillRoundRectGradient(rect, t.glassRadius, t.pageGlassTop, t.pageGlassBot);
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, rect.width - 0.5f, rect.height - 0.5f), t.glassRadius,
                                t.cardBorder, 1.0f);
    });
    host_->setRoot(content);
    host_->setKeyHook([this](unsigned key) {
        if (key == Key::Escape) {
            close();
            return true;
        }
        return false;
    });
    host_->setOnClosed([this] {
        open_ = false;
        if (onClosed_) {
            onClosed_();
        }
    });
    if (!host_->create()) {
        host_.reset();
        return false;
    }

    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const float left = static_cast<float>(work.left) / scale;
    const float top = static_cast<float>(work.top) / scale;
    const float right = static_cast<float>(work.right) / scale;
    const float bottom = static_cast<float>(work.bottom) / scale;

    constexpr float kEdge = 4.0f;
    float x = anchor.x;
    if (align == HorizontalAlign::End) {
        x = anchor.x + anchor.width - width;
    } else if (align == HorizontalAlign::Center) {
        x = anchor.x + (anchor.width - width) * 0.5f;
    }
    float y = anchor.bottom() + gap;
    if (y + height > bottom - kEdge) {
        y = anchor.y - height - gap;
    }
    if (y < top + kEdge) {
        y = top + kEdge;
    }
    if (x + width > right - kEdge) {
        x = right - kEdge - width;
    }
    if (x < left + kEdge) {
        x = left + kEdge;
    }
    host_->moveTo(x * scale, y * scale);
    open_ = true;
    watchArmed_ = false;
    watchHadFocus_ = false;
    host_->show();
    if (void* handle = host_->nativeHandle()) {
        SetForegroundWindow(static_cast<HWND>(handle));
    }
    // Non-activating owners (the resident home panel) never take activation away from
    // the popup, so watch outside clicks explicitly.
    watchTimer_.start(80, [this] {
        if (!open_ || !host_ || host_->nativeHandle() == nullptr) {
            watchTimer_.stop();
            return;
        }
        HWND hwnd = static_cast<HWND>(host_->nativeHandle());
        const bool buttonDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0 ||
                                (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        if (!watchArmed_) {
            if (!buttonDown) {
                watchArmed_ = true;
            }
            return;
        }
        POINT cursor{};
        GetCursorPos(&cursor);
        RECT rect{};
        GetWindowRect(hwnd, &rect);
        const bool inside = cursor.x >= rect.left && cursor.x < rect.right && cursor.y >= rect.top &&
                            cursor.y < rect.bottom;
        if (buttonDown && !inside) {
            close();
            return;
        }
        const HWND foreground = GetForegroundWindow();
        if (foreground == hwnd) {
            watchHadFocus_ = true;
        } else if (watchHadFocus_) {
            close();
        }
    });
    openPopups().push_back(this);
    return true;
}

void PopupHost::close()
{
    auto& popups = openPopups();
    popups.erase(std::remove(popups.begin(), popups.end(), this), popups.end());
    watchTimer_.stop();
    watchArmed_ = false;
    watchHadFocus_ = false;
    if (host_ && host_->nativeHandle() != nullptr) {
        host_->close(); // synchronous WM_CLOSE -> WM_DESTROY -> onClosed callback
    } else {
        open_ = false;
    }
}

} // namespace ui::platform