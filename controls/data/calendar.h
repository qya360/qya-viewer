#pragma once

#include <functional>

#include "base/widget.h"

namespace ui {

// Month calendar grid. It never reads
// the system clock: "today" and the initial month are supplied by the caller through
// setToday() / constructor, so the control stays deterministic and testable.
class Calendar : public Widget {
public:
    Calendar(int year = 2026, int month = 12);

    void setDisplayedMonth(int year, int month);
    int year() const { return year_; }
    int month() const { return month_; }

    // day == 0 clears the today / selection marker.
    void setToday(int year, int month, int day);
    void setSelectedDate(int year, int month, int day);
    bool hasSelection() const { return hasSelection_; }
    int selectedYear() const { return selectedYear_; }
    int selectedMonth() const { return selectedMonth_; }
    int selectedDay() const { return selectedDay_; }

    void setOnDateSelected(std::function<void(int year, int month, int day)> callback);
    void setOnMonthChanged(std::function<void(int year, int month)> callback);
    // Optional per-day marker bitmask provider (bit 0: primary dot, bit 1: secondary dot).
    void setMarkerProvider(std::function<int(int year, int month, int day)> provider);
    // Maps a point in calendar-local coordinates to a date cell (including adjacent-month cells).
    bool dateAt(const Point& local, int& outYear, int& outMonth, int& outDay) const;

    Size preferredSize() const override;

    void onMouseMove(Event& event) override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onClick(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    int firstWeekday() const; // Monday = 0
    void changeMonth(int delta);
    Rect gridRect() const;
    Rect cellRect(int index) const;
    Rect prevButton() const;
    Rect nextButton() const;

    int year_ = 2026;
    int month_ = 12;
    bool hasToday_ = false;
    int todayYear_ = 0;
    int todayMonth_ = 0;
    int todayDay_ = 0;
    bool hasSelection_ = false;
    int selectedYear_ = 0;
    int selectedMonth_ = 0;
    int selectedDay_ = 0;
    int hoverCell_ = -1;
    int hoverNav_ = 0; // -1 previous, +1 next, 0 none
    std::function<void(int, int, int)> onDateSelected_;
    std::function<void(int, int)> onMonthChanged_;
    std::function<int(int, int, int)> markerProvider_;
};

} // namespace ui