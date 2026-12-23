#include "window/timer.h"

#include <windows.h>

#include <map>
#include <utility>

namespace ui::platform {
namespace {

std::map<UINT_PTR, std::function<void()>>& timerCallbacks()
{
    static std::map<UINT_PTR, std::function<void()>> callbacks;
    return callbacks;
}

void CALLBACK timerProc(HWND, UINT, UINT_PTR id, DWORD)
{
    auto& callbacks = timerCallbacks();
    auto it = callbacks.find(id);
    if (it == callbacks.end() || !it->second) {
        return;
    }
    // Copy first: the callback is allowed to stop/destroy the timer (which erases this entry).
    const std::function<void()> callback = it->second;
    callback();
}

} // namespace

Timer::Timer() = default;

Timer::~Timer()
{
    stop();
}

void Timer::start(unsigned intervalMs, std::function<void()> callback)
{
    stop();
    if (intervalMs == 0) {
        return;
    }
    const UINT_PTR id = SetTimer(nullptr, 0, intervalMs, &timerProc);
    if (id == 0) {
        return;
    }
    id_ = static_cast<std::uintptr_t>(id);
    timerCallbacks()[id] = std::move(callback);
}

void Timer::stop()
{
    if (id_ == 0) {
        return;
    }
    const UINT_PTR id = static_cast<UINT_PTR>(id_);
    KillTimer(nullptr, id);
    timerCallbacks().erase(id);
    id_ = 0;
}

} // namespace ui::platform