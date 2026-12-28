#include "controls/form/text_area.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "window/clipboard.h"
#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kPaddingX = 10.0f;
constexpr float kPaddingY = 8.0f;
constexpr unsigned kBlinkMs = 530;
} // namespace

TextArea::TextArea(std::wstring text)
{
    edit_.setText(std::move(text));
    setFocusable(true);
    setCursor(CursorShape::IBeam);
}

TextArea::~TextArea()
{
    blinkTimer_.stop();
}

void TextArea::setText(std::wstring text)
{
    composition_.clear();
    if (edit_.text() == text) {
        return;
    }
    edit_.setText(std::move(text));
    formats_.clear();
    ++linesGeneration_;
    scrollY_ = 0.0f;
    invalidate();
}

void TextArea::setTextWithFormats(std::wstring text, std::vector<TextRunFormat> formats)
{
    composition_.clear();
    edit_.setText(text);
    setFormats(std::move(formats));
    ++linesGeneration_;
    invalidate();
    notifyChanged();
}

void TextArea::setFormats(std::vector<TextRunFormat> formats)
{
    const std::size_t maxLen = edit_.text().size();
    std::vector<TextRunFormat> normalized;
    for (TextRunFormat run : formats) {
        run.flags &= 15u;
        run.fontSize = run.fontSize > 0.0f ? std::clamp(run.fontSize, 8.0f, 48.0f) : 0.0f;
        run.color &= 0xFFFFFFu;
        if (run.flags == 0 && run.fontSize <= 0.0f && run.color == 0) {
            continue;
        }
        run.start = std::min(run.start, maxLen);
        const std::size_t end = std::min(run.start + run.length, maxLen);
        run.length = end > run.start ? end - run.start : 0;
        if (run.length > 0) {
            normalized.push_back(run);
        }
    }
    std::sort(normalized.begin(), normalized.end(), [](const TextRunFormat& a, const TextRunFormat& b) {
        return a.start < b.start;
    });
    formats_.clear();
    for (TextRunFormat& run : normalized) {
        // Rich runs are non-overlapping; later overlapping runs just trim against the previous end.
        if (!formats_.empty()) {
            TextRunFormat& prev = formats_.back();
            const std::size_t prevEnd = prev.start + prev.length;
            const std::size_t end = run.start + run.length;
            if (run.start < prevEnd) {
                if (end <= prevEnd) {
                    continue;
                }
                run.start = prevEnd;
                run.length = end - prevEnd;
            }
            auto sameFormat = [](const TextRunFormat& a, const TextRunFormat& b) {
                return a.flags == b.flags && a.fontSize == b.fontSize && a.color == b.color;
            };
            if (sameFormat(prev, run) && prev.start + prev.length == run.start) {
                prev.length += run.length;
                continue;
            }
        }
        formats_.push_back(run);
    }
    ++linesGeneration_;
    invalidate();
}

bool TextArea::toggleSelectionFormat(unsigned flag)
{
    flag &= 15u;
    if (flag == 0 || !edit_.hasSelection() || readOnly_) {
        return false;
    }
    const std::size_t selStart = edit_.selectionStart();
    const std::size_t selEnd = edit_.selectionEnd();
    const std::size_t textLen = edit_.text().size();
    bool allSet = true;
    for (std::size_t i = selStart; i < selEnd; ++i) {
        if ((formatFlagsAt(i) & flag) == 0) {
            allSet = false;
            break;
        }
    }
    std::vector<std::size_t> cuts{ 0, textLen };
    auto addCut = [&](std::size_t pos) {
        if (pos > 0 && pos < textLen) {
            cuts.push_back(pos);
        }
    };
    addCut(selStart);
    addCut(selEnd);
    for (const TextRunFormat& run : formats_) {
        addCut(run.start);
        addCut(run.start + run.length);
    }
    std::sort(cuts.begin(), cuts.end());
    cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
    std::vector<TextRunFormat> next;
    for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
        const std::size_t from = cuts[i];
        const std::size_t to = cuts[i + 1];
        if (to <= from) {
            continue;
        }
        TextRunFormat style;
        style.flags = formatFlagsAt(from);
        style.fontSize = formatFontSizeAt(from);
        style.color = formatColorAt(from);
        bool inSelection = from >= selStart && to <= selEnd;
        if (inSelection) {
            style.flags = allSet ? (style.flags & ~flag) : (style.flags | flag);
        }
        style.flags &= 15u;
        if (style.flags == 0 && style.fontSize <= 0.0f && style.color == 0) {
            continue;
        }
        if (!next.empty() && next.back().start + next.back().length == from &&
            next.back().flags == style.flags && next.back().fontSize == style.fontSize &&
            next.back().color == style.color) {
            next.back().length += to - from;
        } else {
            next.push_back(TextRunFormat{ from, to - from, style.flags, style.fontSize, style.color });
        }
    }
    formats_ = std::move(next);
    ++linesGeneration_;
    invalidate();
    notifyChanged();
    notifySelectionChanged();
    return true;
}

unsigned TextArea::selectionFormatFlags() const
{
    if (edit_.hasSelection()) {
        unsigned common = 15u;
        for (std::size_t i = edit_.selectionStart(); i < edit_.selectionEnd(); ++i) {
            common &= formatFlagsAt(i);
        }
        return common & 15u;
    }
    if (edit_.text().empty()) {
        return 0;
    }
    const std::size_t pos = edit_.caret() > 0 ? edit_.caret() - 1 : 0;
    return formatFlagsAt(pos) & 15u;
}

void TextArea::setOnSelectionChanged(std::function<void()> callback)
{
    onSelectionChanged_ = std::move(callback);
}

void TextArea::setSelection(std::size_t start, std::size_t end)
{
    const std::size_t length = edit_.text().size();
    start = std::min(start, length);
    end = std::min(end, length);
    if (start > end) {
        std::swap(start, end);
    }
    if (start == end) {
        edit_.setCaret(start, false);
    } else {
        edit_.setCaret(start, false);
        edit_.setCaret(end, true);
    }
    resetBlink();
    invalidate();
    notifySelectionChanged();
}

void TextArea::notifySelectionChanged()
{
    if (onSelectionChanged_) {
        onSelectionChanged_();
    }
}

unsigned TextArea::formatFlagsAt(std::size_t pos) const
{
    for (const TextRunFormat& run : formats_) {
        if (pos >= run.start && pos < run.start + run.length) {
            return run.flags;
        }
        if (run.start > pos) {
            break;
        }
    }
    return 0;
}

float TextArea::formatFontSizeAt(std::size_t pos) const
{
    for (const TextRunFormat& run : formats_) {
        if (pos >= run.start && pos < run.start + run.length) {
            return run.fontSize;
        }
        if (run.start > pos) {
            break;
        }
    }
    return 0.0f;
}

unsigned TextArea::formatColorAt(std::size_t pos) const
{
    for (const TextRunFormat& run : formats_) {
        if (pos >= run.start && pos < run.start + run.length) {
            return run.color;
        }
        if (run.start > pos) {
            break;
        }
    }
    return 0u;
}

float TextArea::selectionFontSize() const
{
    if (edit_.text().empty()) {
        return 0.0f;
    }
    const std::size_t pos = edit_.hasSelection() ? edit_.selectionStart()
                                                 : (edit_.caret() > 0 ? edit_.caret() - 1 : 0);
    return formatFontSizeAt(pos);
}

unsigned TextArea::selectionColor() const
{
    if (edit_.text().empty()) {
        return 0u;
    }
    const std::size_t pos = edit_.hasSelection() ? edit_.selectionStart()
                                                 : (edit_.caret() > 0 ? edit_.caret() - 1 : 0);
    return formatColorAt(pos);
}

bool TextArea::setSelectionFontSize(float size)
{
    if (!edit_.hasSelection() || readOnly_) {
        return false;
    }
    size = size > 0.0f ? std::clamp(size, 8.0f, 48.0f) : 0.0f;
    const std::size_t selStart = edit_.selectionStart();
    const std::size_t selEnd = edit_.selectionEnd();
    const std::size_t textLen = edit_.text().size();
    std::vector<std::size_t> cuts{ 0, textLen };
    auto addCut = [&](std::size_t pos) {
        if (pos > 0 && pos < textLen) {
            cuts.push_back(pos);
        }
    };
    addCut(selStart);
    addCut(selEnd);
    for (const TextRunFormat& run : formats_) {
        addCut(run.start);
        addCut(run.start + run.length);
    }
    std::sort(cuts.begin(), cuts.end());
    cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
    std::vector<TextRunFormat> next;
    for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
        const std::size_t from = cuts[i];
        const std::size_t to = cuts[i + 1];
        if (to <= from) {
            continue;
        }
        TextRunFormat style;
        style.flags = formatFlagsAt(from);
        style.fontSize = formatFontSizeAt(from);
        style.color = formatColorAt(from);
        if (from >= selStart && to <= selEnd) {
            style.fontSize = size;
        }
        if (style.flags == 0 && style.fontSize <= 0.0f && style.color == 0) {
            continue;
        }
        if (!next.empty() && next.back().start + next.back().length == from &&
            next.back().flags == style.flags && next.back().fontSize == style.fontSize &&
            next.back().color == style.color) {
            next.back().length += to - from;
        } else {
            next.push_back(TextRunFormat{ from, to - from, style.flags, style.fontSize, style.color });
        }
    }
    formats_ = std::move(next);
    ++linesGeneration_;
    invalidate();
    notifyChanged();
    notifySelectionChanged();
    return true;
}

bool TextArea::setSelectionColor(unsigned rgb)
{
    if (!edit_.hasSelection() || readOnly_) {
        return false;
    }
    rgb &= 0xFFFFFFu;
    const std::size_t selStart = edit_.selectionStart();
    const std::size_t selEnd = edit_.selectionEnd();
    const std::size_t textLen = edit_.text().size();
    std::vector<std::size_t> cuts{ 0, textLen };
    auto addCut = [&](std::size_t pos) {
        if (pos > 0 && pos < textLen) {
            cuts.push_back(pos);
        }
    };
    addCut(selStart);
    addCut(selEnd);
    for (const TextRunFormat& run : formats_) {
        addCut(run.start);
        addCut(run.start + run.length);
    }
    std::sort(cuts.begin(), cuts.end());
    cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());
    std::vector<TextRunFormat> next;
    for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
        const std::size_t from = cuts[i];
        const std::size_t to = cuts[i + 1];
        if (to <= from) {
            continue;
        }
        TextRunFormat style;
        style.flags = formatFlagsAt(from);
        style.fontSize = formatFontSizeAt(from);
        style.color = formatColorAt(from);
        if (from >= selStart && to <= selEnd) {
            style.color = rgb;
        }
        if (style.flags == 0 && style.fontSize <= 0.0f && style.color == 0) {
            continue;
        }
        if (!next.empty() && next.back().start + next.back().length == from &&
            next.back().flags == style.flags && next.back().fontSize == style.fontSize &&
            next.back().color == style.color) {
            next.back().length += to - from;
        } else {
            next.push_back(TextRunFormat{ from, to - from, style.flags, style.fontSize, style.color });
        }
    }
    formats_ = std::move(next);
    ++linesGeneration_;
    invalidate();
    notifyChanged();
    notifySelectionChanged();
    return true;
}

float TextArea::measureStyledRange(std::size_t start, std::size_t count) const
{
    const theme::Tokens& t = theme::tokens();
    if (count == 0) {
        return 0.0f;
    }
    if (formats_.empty()) {
        return render::measureText(t.fontFamily, t.fontSizeBase, false, edit_.text().substr(start, count)).width;
    }
    const std::wstring& text = edit_.text();
    const std::size_t end = std::min(text.size(), start + count);
    float width = 0.0f;
    std::size_t pos = start;
    while (pos < end) {
        const unsigned flags = formatFlagsAt(pos);
        const float fsize = formatFontSizeAt(pos);
        const unsigned fcolor = formatColorAt(pos);
        (void)fcolor;
        std::size_t runEnd = pos + 1;
        while (runEnd < end && formatFlagsAt(runEnd) == flags && formatFontSizeAt(runEnd) == fsize) {
            ++runEnd;
        }
        const float useSize = fsize > 0.0f ? fsize : t.fontSizeBase;
        width += render::measureTextStyled(t.fontFamily, useSize, (flags & kTextFormatBold) != 0,
                                           (flags & kTextFormatItalic) != 0, false, false,
                                           text.substr(pos, runEnd - pos)).width;
        pos = runEnd;
    }
    return width;
}

void TextArea::drawStyledLine(Painter& painter, const Rect& area, float y, float lineHeight, std::size_t start,
                              std::size_t end, const Color& color) const
{
    const theme::Tokens& t = theme::tokens();
    if (end <= start) {
        return;
    }
    const std::wstring& text = edit_.text();
    if (formats_.empty()) {
        painter.drawText(text.substr(start, end - start), Rect{ area.x, y, area.width + 1.0f, lineHeight }, color,
                         t.fontSizeBase, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
        return;
    }
    float x = area.x;
    std::size_t pos = start;
    while (pos < end) {
        const unsigned flags = formatFlagsAt(pos);
        const float fsize = formatFontSizeAt(pos);
        const unsigned fcolor = formatColorAt(pos);
        std::size_t runEnd = pos + 1;
        while (runEnd < end && formatFlagsAt(runEnd) == flags && formatFontSizeAt(runEnd) == fsize &&
               formatColorAt(runEnd) == fcolor) {
            ++runEnd;
        }
        const std::wstring part = text.substr(pos, runEnd - pos);
        const float useSize = fsize > 0.0f ? fsize : t.fontSizeBase;
        const Color useColor = fcolor != 0 ? Color::rgb(static_cast<std::uint8_t>((fcolor >> 16) & 0xFF),
                                                        static_cast<std::uint8_t>((fcolor >> 8) & 0xFF),
                                                        static_cast<std::uint8_t>(fcolor & 0xFF))
                                           : color;
        const float runWidth = render::measureTextStyled(t.fontFamily, useSize, (flags & kTextFormatBold) != 0,
                                                         (flags & kTextFormatItalic) != 0, false, false, part)
                                   .width;
        painter.drawTextStyled(part, Rect{ x, y, runWidth + 2.0f, lineHeight }, useColor, useSize,
                               (flags & kTextFormatBold) != 0 ? FontWeight::Bold : FontWeight::Regular,
                               (flags & kTextFormatItalic) != 0, (flags & kTextFormatUnderline) != 0,
                               (flags & kTextFormatStrike) != 0, TextAlign::Left, TextVAlign::Middle, false);
        x += runWidth;
        pos = runEnd;
    }
}

void TextArea::adjustFormatsForEdit(const std::wstring& oldText, const std::wstring& newText)
{
    if (formats_.empty()) {
        return;
    }
    const std::size_t oldLen = oldText.size();
    const std::size_t newLen = newText.size();
    std::size_t prefix = 0;
    while (prefix < oldLen && prefix < newLen && oldText[prefix] == newText[prefix]) {
        ++prefix;
    }
    std::size_t suffix = 0;
    while (suffix < oldLen - prefix && suffix < newLen - prefix &&
           oldText[oldLen - 1 - suffix] == newText[newLen - 1 - suffix]) {
        ++suffix;
    }
    const std::size_t oldEnd = oldLen - suffix;
    const std::size_t inserted = newLen - prefix - suffix;
    const long long delta = static_cast<long long>(newLen) - static_cast<long long>(oldLen);
    struct Piece {
        std::size_t start = 0;
        std::size_t end = 0;
        unsigned flags = 0;
        float fontSize = 0.0f;
        unsigned color = 0;
    };
    std::vector<Piece> pieces;
    for (const TextRunFormat& run : formats_) {
        const std::size_t start = run.start;
        const std::size_t end = run.start + run.length;
        if (start < prefix) {
            const std::size_t leftEnd = std::min(end, prefix);
            if (leftEnd > start) {
                pieces.push_back(Piece{ start, leftEnd, run.flags, run.fontSize, run.color });
            }
        }
        if (end > oldEnd) {
            const std::size_t rightFrom = std::max(start, oldEnd);
            if (end > rightFrom) {
                const long long shiftedStart = static_cast<long long>(rightFrom) + delta;
                const long long shiftedEnd = static_cast<long long>(end) + delta;
                if (shiftedEnd > shiftedStart && shiftedStart >= 0) {
                    pieces.push_back(Piece{ static_cast<std::size_t>(shiftedStart),
                                            static_cast<std::size_t>(shiftedEnd), run.flags, run.fontSize,
                                            run.color });
                }
            }
        }
        if (inserted > 0 && start < prefix && end > oldEnd) {
            pieces.push_back(Piece{ prefix, prefix + inserted, run.flags, run.fontSize, run.color });
        } else if (inserted > 0 && oldLen == 0 && start == 0 && end == 0) {
            pieces.push_back(Piece{ prefix, prefix + inserted, run.flags, run.fontSize, run.color });
        }
    }
    std::sort(pieces.begin(), pieces.end(), [](const Piece& a, const Piece& b) { return a.start < b.start; });
    formats_.clear();
    for (const Piece& piece : pieces) {
        if (piece.end <= piece.start || (piece.flags == 0 && piece.fontSize <= 0.0f && piece.color == 0)) {
            continue;
        }
        if (!formats_.empty()) {
            TextRunFormat& prev = formats_.back();
            const std::size_t prevEnd = prev.start + prev.length;
            if (piece.start <= prevEnd) {
                if (piece.end <= prevEnd) {
                    continue;
                }
                if (prev.flags == piece.flags && prev.fontSize == piece.fontSize && prev.color == piece.color) {
                    prev.length = piece.end - prev.start;
                    continue;
                }
                continue;
            }
            if (prev.flags == piece.flags && prev.fontSize == piece.fontSize && prev.color == piece.color &&
                prevEnd == piece.start) {
                prev.length += piece.end - piece.start;
                continue;
            }
        }
        formats_.push_back(TextRunFormat{ piece.start, piece.end - piece.start, piece.flags, piece.fontSize,
                                         piece.color });
    }
    ++linesGeneration_;
}

void TextArea::setPlaceholder(std::wstring placeholder)
{
    if (placeholder_ == placeholder) {
        return;
    }
    placeholder_ = std::move(placeholder);
    invalidate();
}

void TextArea::setReadOnly(bool readOnly)
{
    if (readOnly_ == readOnly) {
        return;
    }
    readOnly_ = readOnly;
    invalidate();
}

void TextArea::setFlush(bool flush)
{
    if (flush_ == flush) {
        return;
    }
    flush_ = flush;
    ++linesGeneration_;
    invalidate();
}

void TextArea::setSurfaceTint(Color background, Color border)
{
    hasSurfaceTint_ = true;
    tintBg_ = background;
    tintBorder_ = border;
    invalidate();
}

void TextArea::clearSurfaceTint()
{
    if (!hasSurfaceTint_) {
        return;
    }
    hasSurfaceTint_ = false;
    invalidate();
}

void TextArea::setOnChanged(std::function<void(const std::wstring&)> callback)
{
    onChanged_ = std::move(callback);
}

Size TextArea::preferredSize() const
{
    return Size{ 220.0f + padding().left + padding().right, 120.0f + padding().top + padding().bottom };
}

Rect TextArea::contentArea() const
{
    if (flush_) {
        return Rect{ 0.0f, 0.0f, width(), height() };
    }
    return Rect{ kPaddingX, kPaddingY, std::max(0.0f, width() - kPaddingX * 2.0f),
                 std::max(0.0f, height() - kPaddingY * 2.0f) };
}

float TextArea::lineHeight() const
{
    const theme::Tokens& t = theme::tokens();
    return t.fontSizeBase * 1.55f;
}

float TextArea::measureRange(std::size_t start, std::size_t count) const
{
    return measureStyledRange(start, count);
}

const std::vector<TextArea::Line>& TextArea::layoutLines()
{
    const float maxWidth = std::max(1.0f, contentArea().width);
    if (measuredGeneration_ == linesGeneration_ && linesWidth_ == maxWidth) {
        return lines_;
    }
    lines_.clear();
    measuredGeneration_ = linesGeneration_;
    linesWidth_ = maxWidth;

    const std::wstring& text = edit_.text();
    if (text.empty()) {
        lines_.push_back(Line{ 0, 0 });
        return lines_;
    }
    const theme::Tokens& t = theme::tokens();
    std::size_t lineStart = 0;
    float cursor = 0.0f;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const wchar_t ch = text[i];
        if (ch == L'\n') {
            lines_.push_back(Line{ lineStart, i });
            lineStart = i + 1;
            cursor = 0.0f;
            continue;
        }
        const unsigned chFlags = formatFlagsAt(i);
        const float charWidth =
            formats_.empty()
                ? render::measureText(t.fontFamily, t.fontSizeBase, false, std::wstring(1, ch)).width
                : render::measureTextStyled(t.fontFamily, t.fontSizeBase, (chFlags & kTextFormatBold) != 0,
                                            (chFlags & kTextFormatItalic) != 0, false, false, std::wstring(1, ch))
                      .width;
        if (cursor + charWidth > maxWidth && i > lineStart) {
            lines_.push_back(Line{ lineStart, i });
            lineStart = i;
            cursor = 0.0f;
        }
        cursor += charWidth;
    }
    lines_.push_back(Line{ lineStart, text.size() });
    return lines_;
}

std::size_t TextArea::indexFromPoint(float localX, float localY)
{
    const std::vector<Line>& lines = layoutLines();
    const Rect area = contentArea();
    const float lh = lineHeight();
    int lineIndex = static_cast<int>((localY - area.y + scrollY_) / lh);
    lineIndex = std::clamp(lineIndex, 0, static_cast<int>(lines.size()) - 1);
    const Line& line = lines[static_cast<std::size_t>(lineIndex)];
    const float target = localX - area.x;
    std::size_t best = line.start;
    float bestDistance = 1e9f;
    for (std::size_t i = line.start; i <= line.end; ++i) {
        const float w = measureRange(line.start, i - line.start);
        const float distance = std::abs(w - target);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

void TextArea::moveCaretVertical(int direction, bool keepAnchor)
{
    const std::vector<Line>& lines = layoutLines();
    const std::size_t caret = edit_.caret();
    int lineIndex = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (caret >= lines[i].start && caret <= lines[i].end) {
            lineIndex = static_cast<int>(i);
            break;
        }
    }
    const float x = measureStyledRange(lines[static_cast<std::size_t>(lineIndex)].start,
                                       caret - lines[static_cast<std::size_t>(lineIndex)].start);
    const int targetLine = std::clamp(lineIndex + direction, 0, static_cast<int>(lines.size()) - 1);
    if (targetLine == lineIndex) {
        edit_.setCaret(caret, keepAnchor);
        return;
    }
    const Line& line = lines[static_cast<std::size_t>(targetLine)];
    std::size_t best = line.start;
    float bestDistance = 1e9f;
    for (std::size_t i = line.start; i <= line.end; ++i) {
        const float w = measureRange(line.start, i - line.start);
        const float distance = std::abs(w - x);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    edit_.setCaret(best, keepAnchor);
}

void TextArea::updateScroll()
{
    const std::vector<Line>& lines = layoutLines();
    const Rect area = contentArea();
    const std::size_t caret = edit_.caret();
    int lineIndex = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (caret >= lines[i].start && caret <= lines[i].end) {
            lineIndex = static_cast<int>(i);
            break;
        }
    }
    const float lh = lineHeight();
    const float caretTop = static_cast<float>(lineIndex) * lh;
    const float caretBottom = caretTop + lh;
    if (caretBottom - scrollY_ > area.height) {
        scrollY_ = caretBottom - area.height;
    }
    if (caretTop < scrollY_) {
        scrollY_ = caretTop;
    }
    const float total = static_cast<float>(lines.size()) * lh;
    scrollY_ = std::clamp(scrollY_, 0.0f, std::max(0.0f, total - area.height));
}

void TextArea::resetBlink()
{
    caretOn_ = true;
    if (focused()) {
        blinkTimer_.start(kBlinkMs, [this] {
            caretOn_ = !caretOn_;
            invalidate();
        });
    }
}

void TextArea::notifyChanged()
{
    ++linesGeneration_;
    if (onChanged_) {
        onChanged_(edit_.text());
    }
}

void TextArea::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void TextArea::onMouseLeave()
{
    hover_ = false;
    invalidate();
}

void TextArea::onMouseDown(Event& event)
{
    if (event.button != MouseButton::Left) {
        return;
    }
    dragging_ = true;
    composition_.clear();
    edit_.setCaret(indexFromPoint(event.x, event.y), event.shift);
    resetBlink();
    invalidate();
    notifySelectionChanged();
    event.handled = true;
}

void TextArea::onMouseMove(Event& event)
{
    if (dragging_) {
        edit_.setCaret(indexFromPoint(event.x, event.y), true);
        resetBlink();
        invalidate();
        notifySelectionChanged();
    }
}

void TextArea::onMouseUp(Event& event)
{
    if (dragging_) {
        dragging_ = false;
        event.handled = true;
    }
}

void TextArea::onWheel(Event& event)
{
    const float step = lineHeight() * 2.0f;
    scrollY_ -= event.wheelDelta > 0 ? step : -step;
    updateScroll();
    invalidate();
    event.handled = true;
}

void TextArea::onKeyDown(Event& event)
{
    composition_.clear();
    const bool shift = event.shift;
    bool changed = false;
    bool textChanged = false;
    const std::wstring oldText = edit_.text();
    switch (event.key) {
    case Key::Left:
        changed = edit_.moveCaretHorizontal(-1, shift);
        event.handled = true;
        break;
    case Key::Right:
        changed = edit_.moveCaretHorizontal(1, shift);
        event.handled = true;
        break;
    case Key::Up:
        moveCaretVertical(-1, shift);
        changed = true;
        event.handled = true;
        break;
    case Key::Down:
        moveCaretVertical(1, shift);
        changed = true;
        event.handled = true;
        break;
    case Key::Home:
        changed = edit_.moveHome(shift);
        event.handled = true;
        break;
    case Key::End:
        changed = edit_.moveEnd(shift);
        event.handled = true;
        break;
    case Key::Backspace:
        if (!readOnly_ && edit_.backspace()) {
            textChanged = true;
            changed = true;
        }
        event.handled = true;
        break;
    case Key::Delete:
        if (!readOnly_ && edit_.deleteForward()) {
            textChanged = true;
            changed = true;
        }
        event.handled = true;
        break;
    case Key::Enter:
        if (!readOnly_) {
            edit_.insert(L"\n");
            textChanged = true;
            changed = true;
        }
        event.handled = true;
        break;
    case Key::A:
        if (event.ctrl) {
            edit_.selectAll();
            changed = true;
            event.handled = true;
        }
        break;
    case Key::C:
        if (event.ctrl) {
            const std::wstring selection = edit_.selectedText();
            if (!selection.empty()) {
                platform::setClipboardText(selection);
            }
            event.handled = true;
            return;
        }
        break;
    case Key::X:
        if (event.ctrl && !readOnly_) {
            const std::wstring selection = edit_.selectedText();
            if (!selection.empty()) {
                platform::setClipboardText(selection);
                if (edit_.insert(L"")) {
                    textChanged = true;
                    changed = true;
                }
            }
            event.handled = true;
            break;
        }
        break;
    case Key::V:
        if (event.ctrl && !readOnly_) {
            const std::wstring clip = platform::clipboardText();
            if (!clip.empty() && edit_.insert(clip)) {
                textChanged = true;
                changed = true;
            }
            event.handled = true;
            break;
        }
        break;
    default:
        break;
    }
    if (textChanged) {
        adjustFormatsForEdit(oldText, edit_.text());
        notifyChanged();
    }
    if (event.handled) {
        if (changed || shift) {
            resetBlink();
            notifySelectionChanged();
        }
        invalidate();
    }
}

void TextArea::onKeyChar(Event& event)
{
    const wchar_t ch = event.ch;
    if (readOnly_ || ch < 0x20 || ch == 0x7F) {
        return;
    }
    const std::wstring oldText = edit_.text();
    if (edit_.insert(std::wstring(1, ch))) {
        adjustFormatsForEdit(oldText, edit_.text());
        resetBlink();
        notifyChanged();
        notifySelectionChanged();
        invalidate();
    }
    event.handled = true;
}

void TextArea::onFocus()
{
    resetBlink();
}

void TextArea::onBlur()
{
    blinkTimer_.stop();
    dragging_ = false;
    caretOn_ = false;
    composition_.clear();
}

void TextArea::onImeComposition(const std::wstring& text)
{
    if (readOnly_) {
        return;
    }
    if (composition_ == text) {
        return;
    }
    composition_ = text;
    resetBlink();
    invalidate();
}

void TextArea::onImeCommit(const std::wstring& text)
{
    if (readOnly_ || text.empty()) {
        return;
    }
    composition_.clear();
    const std::wstring oldText = edit_.text();
    if (edit_.insert(text)) {
        adjustFormatsForEdit(oldText, edit_.text());
        resetBlink();
        notifyChanged();
        invalidate();
    }
}

void TextArea::onImeEnd()
{
    if (composition_.empty()) {
        return;
    }
    composition_.clear();
    resetBlink();
    invalidate();
}

bool TextArea::caretRect(Rect& pageRect) const
{
    const Rect abs = absoluteBounds();
    const Rect area = contentArea();
    const float lh = lineHeight();
    const std::vector<Line>& lines = const_cast<TextArea*>(this)->layoutLines();
    const std::size_t caret = edit_.caret();
    std::size_t lineIndex = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (caret >= lines[i].start && caret <= lines[i].end) {
            lineIndex = i;
            break;
        }
    }
    const Line& line = lines[std::min(lineIndex, lines.size() - 1)];
    const float compW = composition_.empty()
                            ? 0.0f
                            : render::measureText(theme::tokens().fontFamily, theme::tokens().fontSizeBase, false,
                                                  composition_)
                                  .width;
    const float x = abs.x + area.x + measureStyledRange(line.start, caret - line.start) + compW;
    const float y = abs.y + area.y + static_cast<float>(lineIndex) * lh - scrollY_;
    pageRect = Rect{ x, y, 2.0f, lh };
    return true;
}

void TextArea::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const bool active = enabled();
    const bool isFocused = focused();
    if (!flush_) {
        Color bg = hasSurfaceTint_ ? tintBg_ : t.controlBg;
        Color border = hasSurfaceTint_ ? tintBorder_ : (hover_ ? t.controlBorderHover : t.controlBorder);
        if (!active) {
            bg = t.controlDisabledBg;
            border = t.controlBorder.withAlpha(18);
        } else if (isFocused) {
            if (!hasSurfaceTint_) {
                bg = t.controlBgHover;
            }
            border = t.accent;
        } else if (hover_ && !hasSurfaceTint_) {
            bg = t.controlBgHover;
        }
        painter.fillRoundRect(rect, t.radiusDefault, bg);
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault, border,
                                1.0f);
        if (isFocused) {
            painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), t.radiusDefault,
                                    t.focusRing, 2.0f);
        }
    } else if (isFocused && active) {
        painter.fillRect(Rect{ 0.0f, height() - 1.0f, width(), 1.0f }, t.accent.withAlpha(150));
    }

    const Rect area = contentArea();
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return;
    }
    updateScroll();
    const float lh = lineHeight();
    painter.save();
    painter.clipRect(area);

    if (edit_.text().empty() && composition_.empty() && !placeholder_.empty()) {
        painter.drawText(placeholder_, Rect{ area.x, area.y, area.width, lh }, t.textTertiary, t.fontSizeBase,
                         FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, true);
    } else {
        const std::vector<Line>& lines = layoutLines();
        const std::wstring& text = edit_.text();
        const std::size_t selStart = edit_.selectionStart();
        const std::size_t selEnd = edit_.selectionEnd();
        const bool hasSelection = edit_.hasSelection();
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const float y = area.y + static_cast<float>(i) * lh - scrollY_;
            if (y + lh < area.y || y > area.bottom()) {
                continue;
            }
            const Line& line = lines[i];
            const Color textColor = active ? t.textPrimary : t.textDisabled;
            if (line.end > line.start) {
                drawStyledLine(painter, area, y, lh, line.start, line.end, textColor);
            }
            if (hasSelection && selStart <= line.end && selEnd >= line.start) {
                const std::size_t from = std::max(selStart, line.start);
                const std::size_t to = std::min(selEnd, line.end);
                const float x1 = area.x + measureStyledRange(line.start, from - line.start);
                const float x2 = area.x + measureStyledRange(line.start, to - line.start);
                painter.fillRect(Rect{ x1, y + 2.0f, std::max(1.0f, x2 - x1), lh - 3.0f }, t.selectBg);
            }
            // Redraw the line's text over the selection highlight so glyphs stay readable.
            if (hasSelection && selStart <= line.end && selEnd >= line.start && line.end > line.start) {
                drawStyledLine(painter, area, y, lh, line.start, line.end, textColor);
            }
        }
        const float compW = composition_.empty()
                                ? 0.0f
                                : render::measureText(t.fontFamily, t.fontSizeBase, false, composition_).width;
        const std::size_t caret = edit_.caret();
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const Line& line = lines[i];
            if (caret >= line.start && caret <= line.end) {
                const float x = area.x + measureRange(line.start, caret - line.start);
                const float y = area.y + static_cast<float>(i) * lh - scrollY_;
                if (isFocused && active && !composition_.empty()) {
                    painter.fillRect(Rect{ x, y + 1.0f, compW + 4.0f, lh - 2.0f }, t.pageGlassTop.withAlpha(235));
                    painter.drawText(composition_, Rect{ x, y, compW + 4.0f, lh }, active ? t.textPrimary : t.textDisabled,
                                     t.fontSizeBase, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
                    painter.fillRect(Rect{ x, y + lh - 4.0f, std::max(1.0f, compW), 1.0f }, t.accent);
                }
                if (isFocused && caretOn_ && active) {
                    const float caretX = x + compW;
                    painter.strokeLine(Point{ caretX, y + 3.0f }, Point{ caretX, y + lh - 3.0f }, t.accent, 1.5f);
                }
                break;
            }
        }
    }
    painter.restore();
}

} // namespace ui