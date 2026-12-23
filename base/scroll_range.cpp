#include "base/scroll_range.h"

#include <algorithm>

namespace ui {

void ScrollRange::setViewportHeight(float viewportHeight)
{
    viewportHeight_ = std::max(0.0f, viewportHeight);
    clamp();
}

void ScrollRange::setContentHeight(float contentHeight)
{
    contentHeight_ = std::max(0.0f, contentHeight);
    maxHeight_ = std::max(contentHeight_, viewportHeight_);
    clamp();
}

void ScrollRange::scrollBy(float delta)
{
    setOffset(offset_ + delta);
}

void ScrollRange::setOffset(float offset)
{
    offset_ = offset;
    clamp();
}

void ScrollRange::scrollToVisible(float top, float bottom)
{
    if (top < offset_) {
        setOffset(top);
    } else if (bottom > offset_ + viewportHeight_) {
        setOffset(bottom - viewportHeight_);
    }
}

float ScrollRange::thumbHeight(float trackLength) const
{
    if (maxHeight_ <= 0.0f || trackLength <= 0.0f) {
        return trackLength;
    }
    const float ratio = viewportHeight_ / maxHeight_;
    return std::max(24.0f, trackLength * std::min(1.0f, ratio));
}

float ScrollRange::thumbTop(float trackLength) const
{
    const float maxOff = maxOffset();
    if (maxOff <= 0.0f) {
        return 0.0f;
    }
    const float travel = std::max(0.0f, trackLength - thumbHeight(trackLength));
    return travel * (offset_ / maxOff);
}

void ScrollRange::clamp()
{
    maxHeight_ = std::max(contentHeight_, viewportHeight_);
    offset_ = std::clamp(offset_, 0.0f, maxOffset());
}

} // namespace ui