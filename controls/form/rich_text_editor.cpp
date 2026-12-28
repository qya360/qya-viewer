#include "controls/form/rich_text_editor.h"

#include <algorithm>
#include <cwctype>
#include <string>
#include <utility>
#include <vector>

#include "base/geometry.h"
#include "controls/basic/button.h"
#include "controls/navigation/context_menu.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {

bool startsWith(const std::wstring& text, const std::wstring& prefix)
{
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

std::size_t orderedPrefixLength(const std::wstring& line)
{
    std::size_t i = 0;
    while (i < line.size() && std::iswdigit(line[i])) {
        ++i;
    }
    if (i > 0 && i + 1 < line.size() && line[i] == L'.' && line[i + 1] == L' ') {
        return i + 2;
    }
    return 0;
}

bool hasPrefix(const std::wstring& line, int kind)
{
    switch (kind) {
    case 1:
        return startsWith(line, L"• ");
    case 2:
        return orderedPrefixLength(line) > 0;
    case 3:
        return startsWith(line, L"☐ ") || startsWith(line, L"☑ ");
    case 4:
        return startsWith(line, L"> ");
    default:
        return false;
    }
}

std::wstring stripAnyPrefix(const std::wstring& line)
{
    for (int kind = 1; kind <= 4; ++kind) {
        if (!hasPrefix(line, kind)) {
            continue;
        }
        if (kind == 2) {
            return line.substr(orderedPrefixLength(line));
        }
        if (kind == 3) {
            return line.substr(2);
        }
        return line.substr(2);
    }
    return line;
}

int currentLinePrefixKind(const std::wstring& text, std::size_t caret)
{
    if (text.empty()) {
        return 0;
    }
    const std::size_t pos = caret > 0 && caret <= text.size() ? caret - 1 : 0;
    std::size_t lineStart = pos > 0 ? text.rfind(L'\n', pos - 1) : std::wstring::npos;
    lineStart = lineStart == std::wstring::npos ? 0 : lineStart + 1;
    std::size_t lineEnd = text.find(L'\n', pos);
    if (lineEnd == std::wstring::npos) {
        lineEnd = text.size();
    }
    const std::wstring line = text.substr(lineStart, lineEnd - lineStart);
    for (int kind = 1; kind <= 4; ++kind) {
        if (hasPrefix(line, kind)) {
            return kind;
        }
    }
    return 0;
}

} // namespace

RichTextEditor::RichTextEditor(std::wstring text)
{
    body_ = add<TextArea>(std::move(text));
    body_->setPlaceholder(L"在这里记录内容…");
    body_->setFlush(true);
    boldButton_ = add<Button>(L"B", Button::Kind::Ghost);
    boldButton_->setTextSize(14.5f);
    boldButton_->setTextBold(true);
    boldButton_->setTooltip(L"粗体");
    italicButton_ = add<Button>(L"I", Button::Kind::Ghost);
    italicButton_->setTextSize(14.5f);
    italicButton_->setTextItalic(true);
    italicButton_->setTooltip(L"斜体");
    underlineButton_ = add<Button>(L"U", Button::Kind::Ghost);
    underlineButton_->setTextSize(14.5f);
    underlineButton_->setTextUnderline(true);
    underlineButton_->setTooltip(L"下划线");
    strikeButton_ = add<Button>(L"S", Button::Kind::Ghost);
    strikeButton_->setTextSize(14.5f);
    strikeButton_->setTextStrike(true);
    strikeButton_->setTooltip(L"删除线");

    auto makeIconButton = [this](const wchar_t* path) {
        Button* button = add<Button>(L"", Button::Kind::Ghost);
        button->setIcon(path);
        button->setIconOnly(true);
        button->setIconSize(14.0f);
        return button;
    };
    bulletButton_ = makeIconButton(L"M8 6h12 M8 12h12 M8 18h12 M4 5h.01 M4 11h.01 M4 17h.01");
    bulletButton_->setTooltip(L"无序列表");
    orderedButton_ = makeIconButton(L"M4 4h1v6 M4 10h2 M4 14h2v2H4v2h2 M11 6h9 M11 12h9 M11 18h9");
    orderedButton_->setTooltip(L"有序列表");
    checklistButton_ = makeIconButton(L"M4 6l2 2l3-3 M12 7h8 M4 14l2 2l3-3 M12 15h8");
    checklistButton_->setTooltip(L"勾选清单");
    quoteButton_ = makeIconButton(L"M5 8h4v4H6a4 4 0 0 0 4 4 M14 8h4v4h-3a4 4 0 0 0 4 4");
    quoteButton_->setTooltip(L"引用");

    sizeButton_ = add<Button>(L"14", Button::Kind::Ghost);
    sizeButton_->setTextSize(10.5f);
    sizeButton_->setTooltip(L"字号");
    colorButton_ = add<Button>(L"A", Button::Kind::Ghost);
    colorButton_->setTextSize(12.0f);
    colorButton_->setTooltip(L"文字颜色");
    imageButton_ = add<Button>(L"图片", Button::Kind::Ghost);
    imageButton_->setTextSize(11.0f);
    imageButton_->setTooltip(L"插入图片");

    sizeMenu_ = add<ContextMenu>();
    sizeMenu_->setItems(std::vector<CommandItem>{ { L"默认字号", L"0" }, { L"12", L"12" }, { L"14", L"14" },
                                                  { L"16", L"16" }, { L"18", L"18" }, { L"22", L"22" } });
    sizeMenu_->setOnSelect([this](const std::wstring& key) {
        float size = 0.0f;
        try {
            size = static_cast<float>(std::stoi(key));
        } catch (...) {
            size = 0.0f;
        }
        applyFontSize(size);
    });
    colorMenu_ = add<ContextMenu>();
    colorMenu_->setItems(std::vector<CommandItem>{
        { L"默认颜色", L"0" },       { L"红色", L"d9534f" }, { L"橙色", L"e67e22" },
        { L"绿色", L"27ae60" },      { L"蓝色", L"3b82f6" }, { L"紫色", L"8e5bd9" } });
    colorMenu_->setOnSelect([this](const std::wstring& key) {
        unsigned rgb = 0;
        try {
            rgb = static_cast<unsigned>(std::stoul(key, nullptr, 16));
        } catch (...) {
            rgb = 0;
        }
        applyColor(rgb);
    });
    sizeButton_->setOnClicked([this] {
        if (sizeMenu_ != nullptr) {
            const Rect b = sizeButton_->bounds();
            sizeMenu_->openAt(Point{ b.x, b.y + b.height });
        }
    });
    colorButton_->setOnClicked([this] {
        if (colorMenu_ != nullptr) {
            const Rect b = colorButton_->bounds();
            colorMenu_->openAt(Point{ b.x, b.y + b.height });
        }
    });

    boldButton_->setOnClicked([this] { toggleFormat(kTextFormatBold); });
    italicButton_->setOnClicked([this] { toggleFormat(kTextFormatItalic); });
    underlineButton_->setOnClicked([this] { toggleFormat(kTextFormatUnderline); });
    strikeButton_->setOnClicked([this] { toggleFormat(kTextFormatStrike); });
    bulletButton_->setOnClicked([this] { toggleLinePrefix(LinePrefix::Bullet); });
    orderedButton_->setOnClicked([this] { toggleLinePrefix(LinePrefix::Ordered); });
    checklistButton_->setOnClicked([this] { toggleLinePrefix(LinePrefix::Checklist); });
    quoteButton_->setOnClicked([this] { toggleLinePrefix(LinePrefix::Quote); });
    imageButton_->setOnClicked([this] {
        if (onImageRequested_) {
            onImageRequested_();
        }
    });
    body_->setOnSelectionChanged([this] { refreshFormatState(); });
}

void RichTextEditor::setText(std::wstring text)
{
    body_->setText(std::move(text));
    refreshFormatState();
}

const std::wstring& RichTextEditor::text() const
{
    return body_->text();
}

void RichTextEditor::setFormats(std::vector<TextRunFormat> formats)
{
    body_->setFormats(std::move(formats));
    refreshFormatState();
}

const std::vector<TextRunFormat>& RichTextEditor::formats() const
{
    return body_->formats();
}

void RichTextEditor::setPlaceholder(std::wstring placeholder)
{
    body_->setPlaceholder(std::move(placeholder));
}

void RichTextEditor::setReadOnly(bool readOnly)
{
    body_->setReadOnly(readOnly);
}

bool RichTextEditor::toggleFormat(unsigned flag)
{
    const bool toggled = body_->toggleSelectionFormat(flag);
    refreshFormatState();
    return toggled;
}

void RichTextEditor::applyFontSize(float size)
{
    if (body_->setSelectionFontSize(size)) {
        refreshFormatState();
    }
}

void RichTextEditor::applyColor(unsigned rgb)
{
    if (body_->setSelectionColor(rgb)) {
        refreshFormatState();
    }
}

void RichTextEditor::toggleLinePrefix(LinePrefix kind)
{
    const int kindValue = static_cast<int>(kind) + 1;
    const std::wstring oldText = body_->text();
    std::size_t selStart = body_->selectionStart();
    std::size_t selEnd = body_->selectionEnd();
    if (selStart > selEnd) {
        std::swap(selStart, selEnd);
    }
    if (selStart > oldText.size()) {
        selStart = oldText.size();
    }
    if (selEnd > oldText.size()) {
        selEnd = oldText.size();
    }
    std::size_t lineStart = selStart > 0 ? oldText.rfind(L'\n', selStart - 1) : std::wstring::npos;
    lineStart = lineStart == std::wstring::npos ? 0 : lineStart + 1;
    const std::size_t anchor = selEnd > selStart && selEnd > 0 ? selEnd - 1 : selStart;
    std::size_t lineEnd = oldText.find(L'\n', anchor);
    if (lineEnd == std::wstring::npos) {
        lineEnd = oldText.size();
    }

    std::vector<std::wstring> lines;
    {
        std::size_t cursor = lineStart;
        while (true) {
            const std::size_t next = oldText.find(L'\n', cursor);
            if (next == std::wstring::npos || next > lineEnd) {
                lines.push_back(oldText.substr(cursor, lineEnd - cursor));
                break;
            }
            lines.push_back(oldText.substr(cursor, next - cursor));
            cursor = next + 1;
        }
    }
    bool allHave = !lines.empty();
    for (const std::wstring& line : lines) {
        if (!hasPrefix(line, kindValue)) {
            allHave = false;
            break;
        }
    }
    std::vector<std::wstring> newLines;
    newLines.reserve(lines.size());
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (allHave) {
            const std::wstring& line = lines[i];
            if (kindValue == 2) {
                newLines.push_back(line.substr(orderedPrefixLength(line)));
            } else {
                newLines.push_back(line.substr(2));
            }
            continue;
        }
        std::wstring stripped = stripAnyPrefix(lines[i]);
        switch (kindValue) {
        case 1:
            newLines.push_back(L"• " + stripped);
            break;
        case 2:
            newLines.push_back(std::to_wstring(i + 1) + L". " + stripped);
            break;
        case 3:
            newLines.push_back(L"☐ " + stripped);
            break;
        case 4:
            newLines.push_back(L"> " + stripped);
            break;
        default:
            newLines.push_back(stripped);
            break;
        }
    }
    std::wstring joined;
    for (std::size_t i = 0; i < newLines.size(); ++i) {
        if (i > 0) {
            joined.push_back(L'\n');
        }
        joined += newLines[i];
    }
    if (joined == oldText.substr(lineStart, lineEnd - lineStart)) {
        return;
    }

    struct Segment {
        std::size_t oldStart = 0;
        long long delta = 0;
    };
    std::vector<Segment> segments;
    {
        std::size_t cursor = lineStart;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            segments.push_back(Segment{ cursor, static_cast<long long>(newLines[i].size()) -
                                                  static_cast<long long>(lines[i].size()) });
            cursor += lines[i].size() + (i + 1 < lines.size() ? 1 : 0);
        }
    }
    const std::wstring newText = oldText.substr(0, lineStart) + joined + oldText.substr(lineEnd);
    auto mapPos = [&](std::size_t pos) {
        long long mapped = static_cast<long long>(pos);
        for (const Segment& segment : segments) {
            if (pos >= segment.oldStart) {
                mapped += segment.delta;
            }
        }
        if (mapped < 0) {
            mapped = 0;
        }
        if (mapped > static_cast<long long>(newText.size())) {
            mapped = static_cast<long long>(newText.size());
        }
        return static_cast<std::size_t>(mapped);
    };
    std::vector<TextRunFormat> adjusted;
    for (const TextRunFormat& run : body_->formats()) {
        const std::size_t from = mapPos(run.start);
        const std::size_t to = mapPos(run.start + run.length);
        if (to > from && run.flags != 0) {
            adjusted.push_back(
                TextRunFormat{ from, to - from, run.flags, run.fontSize, run.color });
        }
    }
    body_->setTextWithFormats(newText, std::move(adjusted));
    body_->setSelection(lineStart, lineStart + joined.size());
    refreshFormatState();
}

void RichTextEditor::refreshFormatState()
{
    const unsigned flags = body_ != nullptr ? body_->selectionFormatFlags() : 0u;
    const int prefixKind =
        body_ != nullptr ? currentLinePrefixKind(body_->text(), body_->selectionStart()) : 0;
    auto apply = [&](Button* button, bool active) {
        if (button == nullptr) {
            return;
        }
        if (active) {
            button->setSurfaceColors(Color::rgba(96, 152, 238, 88), Color::rgba(110, 168, 246, 118),
                                     Color::rgba(120, 178, 255, 140), Color::rgb(245, 250, 255));
        } else {
            button->clearSurfaceColors();
        }
    };
    apply(boldButton_, (flags & kTextFormatBold) != 0);
    apply(italicButton_, (flags & kTextFormatItalic) != 0);
    apply(underlineButton_, (flags & kTextFormatUnderline) != 0);
    apply(strikeButton_, (flags & kTextFormatStrike) != 0);
    apply(bulletButton_, prefixKind == 1);
    apply(orderedButton_, prefixKind == 2);
    apply(checklistButton_, prefixKind == 3);
    apply(quoteButton_, prefixKind == 4);
    if (sizeButton_ != nullptr && body_ != nullptr) {
        const float size = body_->selectionFontSize();
        sizeButton_->setText(size > 0.0f ? std::to_wstring(static_cast<int>(size + 0.5f)) : L"14");
    }
    if (colorButton_ != nullptr && body_ != nullptr) {
        const unsigned rgb = body_->selectionColor();
        if (rgb != 0) {
            colorButton_->setSurfaceColors(Color::rgba(160, 195, 240, 24), Color::rgba(160, 195, 240, 40),
                                           Color::rgba(160, 195, 240, 56),
                                           Color::rgb(static_cast<std::uint8_t>((rgb >> 16) & 0xFF),
                                                      static_cast<std::uint8_t>((rgb >> 8) & 0xFF),
                                                      static_cast<std::uint8_t>(rgb & 0xFF)));
        } else {
            colorButton_->clearSurfaceColors();
        }
    }
}

void RichTextEditor::setEditingEnabled(bool enabled)
{
    body_->setEnabled(enabled);
    boldButton_->setEnabled(enabled);
    italicButton_->setEnabled(enabled);
    underlineButton_->setEnabled(enabled);
    strikeButton_->setEnabled(enabled);
    bulletButton_->setEnabled(enabled);
    orderedButton_->setEnabled(enabled);
    checklistButton_->setEnabled(enabled);
    quoteButton_->setEnabled(enabled);
    sizeButton_->setEnabled(enabled);
    colorButton_->setEnabled(enabled);
    imageButton_->setEnabled(enabled);
}

void RichTextEditor::setOnChanged(std::function<void(const std::wstring&)> callback)
{
    body_->setOnChanged(std::move(callback));
}

void RichTextEditor::setOnImageRequested(std::function<void()> callback)
{
    onImageRequested_ = std::move(callback);
}

void RichTextEditor::setSurfaceTint(Color background, Color border)
{
    hasSurfaceTint_ = true;
    tintBg_ = background;
    tintBorder_ = border;
    invalidate();
}

void RichTextEditor::clearSurfaceTint()
{
    if (!hasSurfaceTint_) {
        return;
    }
    hasSurfaceTint_ = false;
    invalidate();
}

void RichTextEditor::paintSelf(Painter& painter)
{
    if (width() <= 0.0f || height() <= 0.0f) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const bool active = enabled();
    const bool focusedNow = body_ != nullptr && body_->focused() && active;
    Color bg = hasSurfaceTint_ ? tintBg_ : t.controlBg;
    Color border = hasSurfaceTint_ ? tintBorder_ : t.controlBorder;
    if (!active) {
        bg = t.controlDisabledBg;
        border = t.controlBorder.withAlpha(18);
    } else if (focusedNow) {
        if (!hasSurfaceTint_) {
            bg = t.controlBgHover;
        }
        border = t.accent;
    }
    painter.fillRoundRect(rect, t.radiusDefault, bg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault, border,
                            1.0f);
    if (focusedNow) {
        painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), t.radiusDefault,
                                t.focusRing, 2.0f);
    }
    painter.strokeLine(Point{ 1.0f, 36.5f }, Point{ width() - 1.0f, 36.5f },
                       hasSurfaceTint_ ? tintBorder_.withAlpha(150) : t.controlBorder.withAlpha(120), 1.0f);
}

void RichTextEditor::arrange()
{
    const float width = bounds().width;
    const float height = bounds().height;
    const float top = 5.0f;
    boldButton_->setBounds(Rect{ 8.0f, top, 28.0f, 26.0f });
    italicButton_->setBounds(Rect{ 38.0f, top, 28.0f, 26.0f });
    underlineButton_->setBounds(Rect{ 68.0f, top, 28.0f, 26.0f });
    strikeButton_->setBounds(Rect{ 98.0f, top, 28.0f, 26.0f });
    bulletButton_->setBounds(Rect{ 132.0f, top, 26.0f, 26.0f });
    orderedButton_->setBounds(Rect{ 160.0f, top, 26.0f, 26.0f });
    checklistButton_->setBounds(Rect{ 188.0f, top, 26.0f, 26.0f });
    quoteButton_->setBounds(Rect{ 216.0f, top, 26.0f, 26.0f });
    sizeButton_->setBounds(Rect{ 248.0f, top, 34.0f, 26.0f });
    colorButton_->setBounds(Rect{ 285.0f, top, 28.0f, 26.0f });
    imageButton_->setBounds(Rect{ 319.0f, top, 52.0f, 26.0f });
    const float bodyTop = 44.0f;
    body_->setBounds(Rect{ 12.0f, bodyTop, std::max(0.0f, width - 24.0f),
                           height > bodyTop + 8.0f ? height - bodyTop - 8.0f : 0.0f });
}

Size RichTextEditor::preferredSize() const
{
    return Size{ 0.0f, 280.0f };
}

} // namespace ui