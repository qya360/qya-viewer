#pragma once

namespace ui {

// Vertical scroll math shared by virtualized views and ScrollArea: keeps the offset
// clamped to [0, maxOffset] and reports the thumb geometry for a track rect.
class ScrollRange {
public:
    void setViewportHeight(float viewportHeight);
    void setContentHeight(float contentHeight);
    void scrollBy(float delta);
    void setOffset(float offset);
    void scrollToVisible(float top, float bottom);

    float offset() const { return offset_; }
    float contentHeight() const { return contentHeight_; }
    float viewportHeight() const { return viewportHeight_; }
    float maxOffset() const { return maxHeight_ > viewportHeight_ ? maxHeight_ - viewportHeight_ : 0.0f; }
    bool scrollable() const { return maxOffset() > 0.0f; }

    // Thumb top and height along a vertical track of length `trackLength`.
    float thumbTop(float trackLength) const;
    float thumbHeight(float trackLength) const;

private:
    void clamp();

    float offset_ = 0.0f;
    float contentHeight_ = 0.0f;
    float viewportHeight_ = 0.0f;
    float maxHeight_ = 0.0f;
};

} // namespace ui