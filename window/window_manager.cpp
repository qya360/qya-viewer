#include "window/window_manager.h"

#include <algorithm>

#include "window/window_host.h"

namespace ui::platform {

void WindowManager::registerWindow(std::wstring id, WindowHost* window)
{
    if (window == nullptr) {
        return;
    }
    for (auto& entry : entries_) {
        if (entry.first == id) {
            entry.second = window;
            return;
        }
    }
    entries_.emplace_back(std::move(id), window);
}

void WindowManager::unregisterWindow(const std::wstring& id)
{
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(),
                                  [&id](const auto& entry) { return entry.first == id; }),
                   entries_.end());
}

WindowHost* WindowManager::find(const std::wstring& id) const
{
    for (const auto& entry : entries_) {
        if (entry.first == id) {
            return entry.second;
        }
    }
    return nullptr;
}

bool WindowManager::isOpen(const std::wstring& id) const
{
    return find(id) != nullptr;
}

void WindowManager::closeWindow(const std::wstring& id)
{
    WindowHost* window = find(id);
    if (window != nullptr) {
        window->close();
    }
}

void WindowManager::closeAll()
{
    // close() destroys the OS window synchronously and re-enters unregisterWindow(),
    // so iterate over a snapshot instead of the live registry.
    const std::vector<std::pair<std::wstring, WindowHost*>> snapshot = entries_;
    for (const auto& entry : snapshot) {
        if (entry.second != nullptr) {
            entry.second->close();
        }
    }
    entries_.clear();
}

} // namespace ui::platform