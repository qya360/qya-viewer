#include "controls/basic/icon_button.h"

#include "theme/tokens.h"

namespace ui {

IconButton::IconButton(const std::wstring& svgPath, Kind kind) : Button(L"", kind)
{
    setIcon(svgPath);
    setIconOnly(true);
}

Size IconButton::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    const float side = t.controlHeight + padding().top + padding().bottom;
    return Size{ side, side };
}

} // namespace ui