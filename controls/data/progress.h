#pragma once

#include "base/widget.h"
#include "window/timer.h"

namespace ui {

// Progress bar. Determinate shows a 0..100 value; the
// indeterminate mode sweeps an accent segment driven by a timer that only runs while
// the mode is active.
class Progress : public Widget {
public:
    explicit Progress(double value = 0.0);
    ~Progress() override;

    void setValue(double value); // clamped to 0..100
    double value() const { return value_; }
    void setShowText(bool showText);
    bool showText() const { return showText_; }
    void setIndeterminate(bool indeterminate);
    bool indeterminate() const { return indeterminate_; }

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    void stopTimer();

    double value_ = 0.0;
    bool showText_ = false;
    bool indeterminate_ = false;
    float phase_ = 0.0f;
    platform::Timer timer_;
};

} // namespace ui