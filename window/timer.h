#pragma once

#include <cstdint>
#include <functional>

namespace ui::platform {

// RAII wrapper around a thread timer (SetTimer with hWnd = nullptr). The callback runs
// on the UI thread while its message loop is pumping; stop()/destruction cancels it.
class Timer {
public:
    Timer();
    ~Timer();
    Timer(const Timer&) = delete;
    Timer& operator=(const Timer&) = delete;

    void start(unsigned intervalMs, std::function<void()> callback);
    void stop();
    bool running() const { return id_ != 0; }

private:
    std::uintptr_t id_ = 0;
};

} // namespace ui::platform