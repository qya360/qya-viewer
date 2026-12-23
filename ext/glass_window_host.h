#pragma once

#include "window/window_host.h"

namespace ui::ext {

// Glass floating window host: paints the approved kui glass gradient backdrop
// (rounded 8 px, RGB(26,40,66) -> RGB(36,52,82), alpha from theme tokens) behind the page.
class GlassWindowHost : public platform::WindowHost {
public:
    explicit GlassWindowHost(const platform::WindowDesc& desc);
    // Switches the backdrop to the more opaque page glass tokens (feature windows).
    void usePageGlass(bool pageGlass);
};

} // namespace ui::ext