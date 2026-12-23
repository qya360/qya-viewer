#include "ext/glass_window_host.h"

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui::ext {

GlassWindowHost::GlassWindowHost(const platform::WindowDesc& desc) : platform::WindowHost(desc)
{
    setBackdrop([](Painter& painter, const Rect& rect) {
        const theme::Tokens& t = theme::tokens();
        painter.fillRoundRectGradient(rect, t.glassRadius, t.glassTop, t.glassBot);
    });
}

void GlassWindowHost::usePageGlass(bool pageGlass)
{
    if (pageGlass) {
        setBackdrop([](Painter& painter, const Rect& rect) {
            const theme::Tokens& t = theme::tokens();
            painter.fillRoundRectGradient(rect, t.glassRadius, t.pageGlassTop, t.pageGlassBot);
        });
    } else {
        setBackdrop([](Painter& painter, const Rect& rect) {
            const theme::Tokens& t = theme::tokens();
            painter.fillRoundRectGradient(rect, t.glassRadius, t.glassTop, t.glassBot);
        });
    }
}

} // namespace ui::ext