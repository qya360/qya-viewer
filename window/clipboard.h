#pragma once

#include <string>

namespace ui::platform {

// Thin wrapper over the system clipboard for plain Unicode text.
std::wstring clipboardText();
bool setClipboardText(const std::wstring& text);

} // namespace ui::platform