#include "controls/data/progress.h"

#include <algorithm>
#include <cmath>
#include <cwchar>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kBarHeight = 6.0f;
constexpr float kTextGap = 8.0f;
constexpr unsigned kAnimIntervalMs = 16;
constexpr float kAnimStep = 0.025f;
constexpr float kSegmentRatio = 0.32f;
} // namespace

Progress::Progress(double value) : value_(std::clamp(value, 0.0, 100.0))
{
}

Progress::~Progress()
{
    stopTimer();
}

void Progress::setValue(double value)
{
    const double clamped = std::clamp(value, 0.0, 100.0);
    if (clamped == value_) {
        return;
    }
    value_ = clamped;
    invalidate();
}

void Progress::setShowText(bool showText)
{
    if (showText_ == showText) {
        return;
    }
    showText_ = showText;
    invalidate();
}

void Progress::setIndeterminate(bool indeterminate)
{
    if (indeterminate_ == indeterminate) {
        return;
    }
    indeterminate_ = indeterminate;
    if (indeterminate_) {
        phase_ = 0.0f;
        timer_.start(kAnimIntervalMs, [this] {
            phase_ += kAnimStep;
            if (phase_ > 1.0f) {
                phase_ -= 1.0f;
            }
            invalidate();
        });
    } else {
        stopTimer();
    }
    invalidate();
}

void Progress::stopTimer()
{
    timer_.stop();
}

Size Progress::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    const float height = showText_ ? t.fontSizeBase * 1.4f : kBarHeight;
    return Size{ 180.0f + padding().left + padding().right, height + padding().top + padding().bottom };
}

void Progress::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float contentWidth = std::max(0.0f, width() - padding().left - padding().right);
    const float contentHeight = std::max(0.0f, height() - padding().top - padding().bottom);
    float textWidth = 0.0f;
    if (showText_) {
        wchar_t buffer[16]{};
        std::swprintf(buffer, 16, L"%d%%", static_cast<int>(std::lround(value_)));
        textWidth = render::measureText(t.fontFamily, t.fontSizeBase, false, buffer).width + kTextGap;
    }
    const float barWidth = std::max(0.0f, contentWidth - textWidth);
    const float barY = padding().top + (contentHeight - kBarHeight) * 0.5f;
    const Rect track{ padding().left, barY, barWidth, kBarHeight };
    const float radius = kBarHeight * 0.5f;

    painter.fillRoundRect(track, radius, t.trackBg);
    painter.save();
    painter.clipRect(track);
    if (indeterminate_) {
        const float segment = std::max(kBarHeight, barWidth * kSegmentRatio);
        const float travel = barWidth + segment;
        const float x = track.x - segment + travel * phase_;
        painter.fillRoundRect(Rect{ x, barY, segment, kBarHeight }, radius, t.accent);
    } else {
        const float fillWidth = barWidth * static_cast<float>(value_ / 100.0);
        if (fillWidth > 0.0f) {
            painter.fillRoundRect(Rect{ track.x, barY, fillWidth, kBarHeight }, radius, t.accent);
        }
    }
    painter.restore();

    if (showText_) {
        wchar_t buffer[16]{};
        std::swprintf(buffer, 16, L"%d%%", static_cast<int>(std::lround(value_)));
        painter.drawText(buffer,
                         Rect{ padding().left + barWidth + kTextGap, padding().top, std::max(0.0f, textWidth - kTextGap),
                               contentHeight },
                         t.textSecondary, t.fontSizeBase, FontWeight::Regular, TextAlign::Right, TextVAlign::Middle,
                         false);
    }
}

} // namespace ui