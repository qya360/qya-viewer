#include "controls/form/select.h"

#include <algorithm>
#include <utility>

#include "base/page.h"
#include "layout/box_layout.h"
#include "render/font_cache.h"
#include "render/painter.h"
#include "render/surfaces.h"
#include "theme/tokens.h"

namespace ui {

namespace {

const wchar_t* const kIconChevron = L"M6 9 L12 15 L18 9";
constexpr float kRowHeight = 28.0f;
constexpr float kListPadding = 4.0f;
constexpr float kPaddingX = 10.0f;

} // namespace

// Option rows live in the popup window's page; the control itself stays on the trigger.
class Select::OptionList : public Widget {
public:
    explicit OptionList(const Select* owner) : owner_(owner)
    {
        setCursor(CursorShape::Hand);
    }

    std::function<void(int)> onPick;

    Size preferredSize() const override
    {
        const float width = std::max(140.0f, minWidth_);
        const float height = kListPadding * 2.0f + kRowHeight * static_cast<float>(options_.size());
        return Size{ width + padding().left + padding().right, height + padding().top + padding().bottom };
    }

    void syncOptions(const std::vector<std::wstring>& options, int selected, float minWidth)
    {
        options_ = options;
        selected_ = selected;
        minWidth_ = minWidth;
        hover_ = -1;
        invalidate();
    }

    void onMouseMove(Event& event) override
    {
        const int index = indexAt(event.y);
        if (index != hover_) {
            hover_ = index;
            invalidate();
        }
    }

    void onMouseLeave() override
    {
        if (hover_ != -1) {
            hover_ = -1;
            invalidate();
        }
    }

    void onMouseDown(Event& event) override
    {
        event.handled = true;
    }

    void onClick(Event& event) override
    {
        event.handled = true;
        const int index = indexAt(event.y);
        if (index >= 0 && index < static_cast<int>(options_.size()) && onPick) {
            onPick(index);
        }
    }

protected:
    void paintSelf(Painter& painter) override
    {
        const theme::Tokens& t = theme::tokens();
        render::paintPopupPanel(painter, Rect{ 0.0f, 0.0f, width(), height() });
        for (std::size_t i = 0; i < options_.size(); ++i) {
            const Rect row{ kListPadding, kListPadding + kRowHeight * static_cast<float>(i),
                            width() - kListPadding * 2.0f, kRowHeight };
            const bool isSelected = static_cast<int>(i) == selected_;
            const bool isHover = static_cast<int>(i) == hover_;
            if (isHover) {
                painter.fillRoundRect(row, t.radiusSmall, t.controlBgHover);
            } else if (isSelected) {
                painter.fillRoundRect(row, t.radiusSmall, t.selectBg);
            }
            const Color textColor = isSelected || isHover ? t.textPrimary : t.textSecondary;
            painter.drawText(options_[i], Rect{ row.x + kPaddingX, row.y, row.width - kPaddingX * 2.0f, row.height },
                             textColor, t.fontSizeBase, isSelected ? FontWeight::Medium : FontWeight::Regular,
                             TextAlign::Left, TextVAlign::Middle, true);
        }
    }

private:
    int indexAt(float localY) const
    {
        if (localY < kListPadding) {
            return -1;
        }
        const int index = static_cast<int>((localY - kListPadding) / kRowHeight);
        return index >= 0 && index < static_cast<int>(options_.size()) ? index : -1;
    }

    const Select* owner_ = nullptr;
    std::vector<std::wstring> options_;
    int selected_ = -1;
    int hover_ = -1;
    float minWidth_ = 140.0f;
};

Select::Select(std::wstring placeholder) : placeholder_(std::move(placeholder))
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
    popup_.setOnClosed([this] { invalidate(); });
}

Select::~Select()
{
    popup_.close();
    popupPage_.reset();
}

void Select::setOptions(std::vector<std::wstring> options)
{
    options_ = std::move(options);
    if (selected_ >= static_cast<int>(options_.size())) {
        selected_ = options_.empty() ? -1 : 0;
    }
    if (selected_ < 0 && !options_.empty()) {
        selected_ = 0;
    }
    if (list_ != nullptr) {
        list_->syncOptions(options_, selected_, width());
    }
    invalidate();
}

void Select::setSelectedIndex(int index)
{
    if (index < -1 || index >= static_cast<int>(options_.size())) {
        return;
    }
    if (selected_ == index) {
        return;
    }
    selected_ = index;
    invalidate();
    if (onChanged_) {
        onChanged_(selected_);
    }
}

void Select::setPlaceholder(std::wstring placeholder)
{
    if (placeholder_ == placeholder) {
        return;
    }
    placeholder_ = std::move(placeholder);
    invalidate();
}

void Select::setOnChanged(std::function<void(int)> callback)
{
    onChanged_ = std::move(callback);
}

void Select::selectIndex(int index)
{
    popup_.close();
    setSelectedIndex(index);
}

Size Select::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float widest = 0.0f;
    for (const std::wstring& option : options_) {
        widest = std::max(widest, render::measureText(t.fontFamily, t.fontSizeBase, false, option).width);
    }
    const float width = std::max(140.0f, widest + kPaddingX * 2.0f + t.iconSize + t.spacingSm);
    return Size{ width + padding().left + padding().right, t.controlHeight + padding().top + padding().bottom };
}

void Select::open()
{
    Page* ownerPage = page();
    if (ownerPage == nullptr || options_.empty()) {
        return;
    }
    Page::ScreenAnchor anchor{};
    if (!ownerPage->locateOnScreen(absoluteBounds(), anchor)) {
        return;
    }
    if (popupPage_ == nullptr) {
        popupPage_ = std::make_unique<Page>();
        popupPage_->setLayout(std::make_unique<HBoxLayout>(0.0f, Padding(0.0f)));
        list_ = popupPage_->add<OptionList>(this);
        list_->onPick = [this](int index) { selectIndex(index); };
    }
    list_->syncOptions(options_, selected_, width());
    popup_.open(popupPage_.get(), anchor.rect, anchor.scale);
    invalidate();
}

void Select::close()
{
    popup_.close();
}

void Select::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void Select::onMouseLeave()
{
    hover_ = false;
    pressed_ = false;
    invalidate();
}

void Select::onMouseDown(Event& event)
{
    if (!enabled() || event.button != MouseButton::Left) {
        return;
    }
    pressed_ = true;
    event.handled = true;
    invalidate();
}

void Select::onMouseUp(Event& event)
{
    if (pressed_) {
        pressed_ = false;
        invalidate();
    }
    event.handled = true;
}

void Select::onClick(Event& event)
{
    event.handled = true;
    if (popup_.isOpen()) {
        popup_.close();
    } else {
        open();
    }
}

void Select::onKeyDown(Event& event)
{
    if (event.key == Key::Down || event.key == Key::Enter || event.key == Key::Space) {
        event.handled = true;
        if (popup_.isOpen()) {
            popup_.close();
        } else {
            open();
        }
    } else if (event.key == Key::Left || event.key == Key::Up) {
        if (!options_.empty() && selected_ > 0) {
            setSelectedIndex(selected_ - 1);
        }
        event.handled = true;
    } else if (event.key == Key::Right) {
        if (!options_.empty() && selected_ + 1 < static_cast<int>(options_.size())) {
            setSelectedIndex(selected_ + 1);
        }
        event.handled = true;
    }
}

void Select::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const bool active = enabled();
    const bool openState = popup_.isOpen();
    Color bg = t.controlBg;
    Color border = hover_ || openState ? t.controlBorderHover : t.controlBorder;
    if (!active) {
        bg = t.controlDisabledBg;
        border = t.controlBorder.withAlpha(18);
    } else if (focused() || openState) {
        bg = t.controlBgHover;
        border = openState ? t.accent : t.controlBorderHover;
    } else if (hover_) {
        bg = t.controlBgHover;
    }
    painter.fillRoundRect(rect, t.radiusDefault, bg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault, border, 1.0f);
    if (focused()) {
        painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), t.radiusDefault,
                                t.focusRing, 1.5f);
    }

    const bool hasValue = selected_ >= 0 && selected_ < static_cast<int>(options_.size());
    const std::wstring& display = hasValue ? options_[static_cast<std::size_t>(selected_)] : placeholder_;
    painter.drawText(display, Rect{ kPaddingX, 0.0f, std::max(0.0f, width() - kPaddingX * 2.0f - t.iconSize), height() },
                     hasValue && active ? t.textPrimary : t.textTertiary, t.fontSizeBase, FontWeight::Regular,
                     TextAlign::Left, TextVAlign::Middle, true);
    const Rect chevron{ width() - kPaddingX - t.iconSize, (height() - t.iconSize) * 0.5f, t.iconSize, t.iconSize };
    painter.drawIcon(kIconChevron, chevron, active ? t.textSecondary : t.textDisabled, t.iconStroke);
}

} // namespace ui