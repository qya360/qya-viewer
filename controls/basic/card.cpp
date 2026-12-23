#include "controls/basic/card.h"

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

Card::Card() = default;

void Card::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    if (rect.empty()) {
        return;
    }
    painter.fillRoundRect(rect, t.radiusLarge, t.cardBg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusLarge, t.cardBorder,
                            1.0f);
}

} // namespace ui