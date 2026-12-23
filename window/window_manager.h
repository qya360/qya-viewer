#pragma once

#include <string>
#include <utility>
#include <vector>

namespace ui::platform {

class WindowHost;

// Owns nothing: a plain registry of top-level windows keyed by a stable id. It gives
// the product shell one place to check whether a feature window is open, to close a
// single window, or to close all windows on exit. Window lifetime stays with the caller.
class WindowManager {
public:
    void registerWindow(std::wstring id, WindowHost* window);
    void unregisterWindow(const std::wstring& id);
    WindowHost* find(const std::wstring& id) const;
    bool isOpen(const std::wstring& id) const;
    int openCount() const { return static_cast<int>(entries_.size()); }

    void closeWindow(const std::wstring& id);
    void closeAll();

private:
    std::vector<std::pair<std::wstring, WindowHost*>> entries_;
};

} // namespace ui::platform