#include "controls/data/calendar.h"

#include <algorithm>
#include <utility>

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {

const wchar_t* const kIconPrev = L"M15 6 L9 12 L15 18";
const wchar_t* const kIconNext = L"M9 6 L15 12 L9 18";
constexpr float kNavWidth = 32.0f;
constexpr float kNavIconSize = 14.0f;
constexpr float kWeekRowHeight = 22.0f;
constexpr float kGridRows = 6.0f;
constexpr int kCellCount = 42;

bool isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month)
{
    static const int kDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) {
        return 30;
    }
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return kDays[month - 1];
}

// Sakamoto's algorithm, Monday = 0.
int weekdayOfFirst(int year, int month)
{
    static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    int y = year;
    if (month < 3) {
        y -= 1;
    }
    const int sunday = (y + y / 4 - y / 100 + y / 400 + t[month - 1] + 1) % 7;
    return (sunday + 6) % 7;
}

} // namespace

Calendar::Calendar(int year, int month)
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
    setDisplayedMonth(year, month);
}

void Calendar::setDisplayedMonth(int year, int month)
{
    year_ = std::clamp(year, 1, 9999);
    month_ = std::clamp(month, 1, 12);
    hoverCell_ = -1;
    invalidate();
}

void Calendar::setToday(int year, int month, int day)
{
    if (day <= 0 || month < 1 || month > 12) {
        hasToday_ = false;
    } else {
        hasToday_ = true;
        todayYear_ = year;
        todayMonth_ = month;
        todayDay_ = std::min(day, daysInMonth(year, month));
    }
    invalidate();
}

void Calendar::setSelectedDate(int year, int month, int day)
{
    if (day <= 0 || month < 1 || month > 12) {
        hasSelection_ = false;
    } else {
        hasSelection_ = true;
        selectedYear_ = year;
        selectedMonth_ = month;
        selectedDay_ = std::min(day, daysInMonth(year, month));
        year_ = std::clamp(year, 1, 9999);
        month_ = month;
    }
    invalidate();
}

void Calendar::setOnDateSelected(std::function<void(int, int, int)> callback)
{
    onDateSelected_ = std::move(callback);
}

void Calendar::setOnMonthChanged(std::function<void(int, int)> callback)
{
    onMonthChanged_ = std::move(callback);
}

void Calendar::setMarkerProvider(std::function<int(int, int, int)> provider)
{
    markerProvider_ = std::move(provider);
    invalidate();
}

bool Calendar::dateAt(const Point& local, int& outYear, int& outMonth, int& outDay) const
{
    const Rect grid = gridRect();
    if (!grid.contains(local)) {
        return false;
    }
    const float cellW = width() / 7.0f;
    const float cellH = theme::tokens().calendarCellHeight;
    const int col = static_cast<int>((local.x - grid.x) / std::max(1.0f, cellW));
    const int row = static_cast<int>((local.y - grid.y) / cellH);
    if (col < 0 || col >= 7 || row < 0 || row >= 6) {
        return false;
    }
    const int cellIndex = row * 7 + col;
    const int dayNumber = cellIndex - firstWeekday() + 1;
    const int days = daysInMonth(year_, month_);
    int year = year_;
    int month = month_;
    int day = dayNumber;
    if (dayNumber < 1) {
        month -= 1;
        if (month < 1) {
            month = 12;
            year -= 1;
        }
        day = daysInMonth(year, month) + dayNumber;
    } else if (dayNumber > days) {
        month += 1;
        if (month > 12) {
            month = 1;
            year += 1;
        }
        day = dayNumber - days;
    }
    outYear = year;
    outMonth = month;
    outDay = day;
    return true;
}

Size Calendar::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    return Size{ 280.0f + padding().left + padding().right,
                 t.headerHeight + kWeekRowHeight + kGridRows * t.calendarCellHeight + padding().top + padding().bottom };
}

int Calendar::firstWeekday() const
{
    return weekdayOfFirst(year_, month_);
}

void Calendar::changeMonth(int delta)
{
    int month = month_ + delta;
    int year = year_;
    while (month < 1) {
        month += 12;
        --year;
    }
    while (month > 12) {
        month -= 12;
        ++year;
    }
    if (year < 1 || year > 9999) {
        return;
    }
    year_ = year;
    month_ = month;
    hoverCell_ = -1;
    invalidate();
    if (onMonthChanged_) {
        onMonthChanged_(year_, month_);
    }
}

Rect Calendar::gridRect() const
{
    const theme::Tokens& t = theme::tokens();
    return Rect{ 0.0f, t.headerHeight + kWeekRowHeight, width(), kGridRows * t.calendarCellHeight };
}

Rect Calendar::cellRect(int index) const
{
    const theme::Tokens& t = theme::tokens();
    const Rect grid = gridRect();
    const float cellW = width() / 7.0f;
    const int row = index / 7;
    const int col = index % 7;
    return Rect{ grid.x + static_cast<float>(col) * cellW, grid.y + static_cast<float>(row) * t.calendarCellHeight, cellW,
                 t.calendarCellHeight };
}

Rect Calendar::prevButton() const
{
    return Rect{ 0.0f, 0.0f, kNavWidth, theme::tokens().headerHeight };
}

Rect Calendar::nextButton() const
{
    return Rect{ width() - kNavWidth, 0.0f, kNavWidth, theme::tokens().headerHeight };
}

void Calendar::onMouseMove(Event& event)
{
    int hoverNav = 0;
    if (prevButton().contains(Point{ event.x, event.y })) {
        hoverNav = -1;
    } else if (nextButton().contains(Point{ event.x, event.y })) {
        hoverNav = 1;
    }
    int hoverCell = -1;
    if (gridRect().contains(Point{ event.x, event.y })) {
        const float cellW = width() / 7.0f;
        const float cellH = theme::tokens().calendarCellHeight;
        const Rect grid = gridRect();
        const int col = static_cast<int>((event.x - grid.x) / std::max(1.0f, cellW));
        const int row = static_cast<int>((event.y - grid.y) / cellH);
        if (col >= 0 && col < 7 && row >= 0 && row < 6) {
            hoverCell = row * 7 + col;
        }
    }
    if (hoverNav != hoverNav_ || hoverCell != hoverCell_) {
        hoverNav_ = hoverNav;
        hoverCell_ = hoverCell;
        invalidate();
    }
}

void Calendar::onMouseLeave()
{
    if (hoverNav_ != 0 || hoverCell_ != -1) {
        hoverNav_ = 0;
        hoverCell_ = -1;
        invalidate();
    }
}

void Calendar::onMouseDown(Event& event)
{
    event.handled = true;
}

void Calendar::onClick(Event& event)
{
    event.handled = true;
    const Point p{ event.x, event.y };
    if (prevButton().contains(p)) {
        changeMonth(-1);
        return;
    }
    if (nextButton().contains(p)) {
        changeMonth(1);
        return;
    }
    const Rect grid = gridRect();
    if (!grid.contains(p)) {
        return;
    }
    const float cellW = width() / 7.0f;
    const float cellH = theme::tokens().calendarCellHeight;
    const int col = static_cast<int>((p.x - grid.x) / std::max(1.0f, cellW));
    const int row = static_cast<int>((p.y - grid.y) / cellH);
    if (col < 0 || col >= 7 || row < 0 || row >= 6) {
        return;
    }
    const int cellIndex = row * 7 + col;
    const int dayNumber = cellIndex - firstWeekday() + 1;
    const int days = daysInMonth(year_, month_);
    int year = year_;
    int month = month_;
    int day = dayNumber;
    if (dayNumber < 1) {
        month -= 1;
        if (month < 1) {
            month = 12;
            year -= 1;
        }
        day = daysInMonth(year, month) + dayNumber;
        setDisplayedMonth(year, month);
        if (onMonthChanged_) {
            onMonthChanged_(year, month);
        }
    } else if (dayNumber > days) {
        month += 1;
        if (month > 12) {
            month = 1;
            year += 1;
        }
        day = dayNumber - days;
        setDisplayedMonth(year, month);
        if (onMonthChanged_) {
            onMonthChanged_(year, month);
        }
    }
    hasSelection_ = true;
    selectedYear_ = year;
    selectedMonth_ = month;
    selectedDay_ = day;
    invalidate();
    if (onDateSelected_) {
        onDateSelected_(year, month, day);
    }
}

void Calendar::onKeyDown(Event& event)
{
    if (event.key == Key::Left) {
        event.handled = true;
        changeMonth(-1);
    } else if (event.key == Key::Right) {
        event.handled = true;
        changeMonth(1);
    }
}

void Calendar::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const int days = daysInMonth(year_, month_);
    const int first = firstWeekday();

    // Header: prev / title / next.
    painter.drawIcon(kIconPrev, Rect{ (kNavWidth - kNavIconSize) * 0.5f, (t.headerHeight - kNavIconSize) * 0.5f,
                                      kNavIconSize, kNavIconSize },
                     hoverNav_ == -1 ? t.textOnAccent : t.textSecondary, t.iconStroke);
    painter.drawIcon(kIconNext, Rect{ width() - kNavWidth + (kNavWidth - kNavIconSize) * 0.5f,
                                      (t.headerHeight - kNavIconSize) * 0.5f, kNavIconSize, kNavIconSize },
                     hoverNav_ == 1 ? t.textOnAccent : t.textSecondary, t.iconStroke);
    const std::wstring title = std::to_wstring(year_) + L"年" + std::to_wstring(month_) + L"月";
    painter.drawText(title, Rect{ kNavWidth, 0.0f, std::max(0.0f, width() - kNavWidth * 2.0f), t.headerHeight },
                     t.textPrimary, t.fontSizeMedium, FontWeight::Medium, TextAlign::Center, TextVAlign::Middle, false);

    // Weekday labels (Monday first).
    static const wchar_t* const kWeekdays[7] = { L"一", L"二", L"三", L"四", L"五", L"六", L"日" };
    const float cellW = width() / 7.0f;
    const float weekY = t.headerHeight;
    for (int col = 0; col < 7; ++col) {
        painter.drawText(kWeekdays[col], Rect{ static_cast<float>(col) * cellW, weekY, cellW, kWeekRowHeight },
                         t.textTertiary, t.fontSizeSmall, FontWeight::Regular, TextAlign::Center, TextVAlign::Middle,
                         false);
    }

    for (int index = 0; index < kCellCount; ++index) {
        const int dayNumber = index - first + 1;
        int cellYear = year_;
        int cellMonth = month_;
        int day = dayNumber;
        bool inMonth = true;
        if (dayNumber < 1) {
            inMonth = false;
            cellMonth -= 1;
            if (cellMonth < 1) {
                cellMonth = 12;
                cellYear -= 1;
            }
            day = daysInMonth(cellYear, cellMonth) + dayNumber;
        } else if (dayNumber > days) {
            inMonth = false;
            cellMonth += 1;
            if (cellMonth > 12) {
                cellMonth = 1;
                cellYear += 1;
            }
            day = dayNumber - days;
        }
        const Rect cell = cellRect(index);
        const bool isSelected = hasSelection_ && cellYear == selectedYear_ && cellMonth == selectedMonth_ &&
                                day == selectedDay_;
        const bool isToday = hasToday_ && cellYear == todayYear_ && cellMonth == todayMonth_ && day == todayDay_;
        const float diameter = std::min(cell.width, cell.height) - 6.0f;
        const Rect circle{ cell.x + (cell.width - diameter) * 0.5f, cell.y + (cell.height - diameter) * 0.5f, diameter,
                           diameter };
        if (isSelected) {
            painter.fillEllipse(circle, t.accent);
        } else if (index == hoverCell_) {
            painter.fillEllipse(circle, t.itemHoverBg);
        }
        if (isToday && !isSelected) {
            painter.strokeEllipse(circle, t.focusRing, 1.0f);
        }
        Color textColor = inMonth ? t.textSecondary : t.textDisabled;
        if (isSelected) {
            textColor = t.textOnAccent;
        } else if (index == hoverCell_ && inMonth) {
            textColor = t.textPrimary;
        }
        const int markerMask = markerProvider_ ? markerProvider_(cellYear, cellMonth, day) : 0;
        if (markerMask != 0) {
            const float dotSize = 3.2f;
            const float gap = 2.0f;
            const int count = (markerMask & 1 ? 1 : 0) + (markerMask & 2 ? 1 : 0);
            float dotX = cell.x + (cell.width - (count * dotSize + (count - 1) * gap)) * 0.5f;
            const float dotY = cell.y + cell.height - dotSize - 0.5f;
            if ((markerMask & 1) != 0) {
                painter.fillEllipse(Rect{ dotX, dotY, dotSize, dotSize }, t.accent);
                dotX += dotSize + gap;
            }
            if ((markerMask & 2) != 0) {
                painter.fillEllipse(Rect{ dotX, dotY, dotSize, dotSize }, t.danger);
            }
        }
        painter.drawText(std::to_wstring(day), cell, textColor, t.fontSizeBase,
                         isSelected ? FontWeight::Medium : FontWeight::Regular, TextAlign::Center, TextVAlign::Middle,
                         false);
    }
    if (focusVisible()) {
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault,
                                t.focusRing, 1.0f);
    }
}

} // namespace ui