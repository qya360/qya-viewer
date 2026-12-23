#pragma once

#include <cstdint>

namespace ui::platform {

// RAII owner of the process-wide GDI+ session. Clears render caches before shutdown.
class GdiplusSession {
public:
    GdiplusSession();
    ~GdiplusSession();
    GdiplusSession(const GdiplusSession&) = delete;
    GdiplusSession& operator=(const GdiplusSession&) = delete;

    bool ok() const { return ok_; }

private:
    std::uintptr_t token_ = 0;
    bool ok_ = false;
};

} // namespace ui::platform