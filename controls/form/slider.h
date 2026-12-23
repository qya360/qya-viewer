#pragma once

#include <functional>

#include "base/widget.h"

namespace ui {

// Continuous value slider with stepped snapping, click-to-jump, drag and keyboard control.
class Slider : public Widget {
public:
    Slider(float minValue = 0.0f, float maxValue = 100.0f, float value = 0.0f);

    void setRange(float minValue, float maxValue);
    void setStep(float step);
    void setValue(float value);
    float value() const { return value_; }
    float minimum() const { return minValue_; }
    float maximum() const { return maxValue_; }
    void setOnChanged(std::function<void(float)> callback);

    Size preferredSize() const override;

    void onMouseEnter() override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onMouseMove(Event& event) override;
    void onMouseUp(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    float trackLeft() const;
    float trackWidth() const;
    float normalized() const;
    void setValueFromX(float localX);
    void commit(float value);

    float minValue_ = 0.0f;
    float maxValue_ = 100.0f;
    float value_ = 0.0f;
    float step_ = 1.0f;
    bool hover_ = false;
    bool dragging_ = false;
    std::function<void(float)> onChanged_;
};

} // namespace ui