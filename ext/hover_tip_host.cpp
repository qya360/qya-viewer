#include "ext/hover_tip_host.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <utility>

#include "base/page.h"
#include "controls/feedback/tooltip.h"
#include "theme/tokens.h"
#include "window/window_host.h"

namespace ui::ext {

namespace {
constexpr float kMaxTipWidth = 300.0f;
constexpr float kAnchorGap = 8.0f;
constexpr float kPanelGap = 10.0f;
} // namespace

HoverTipHost::HoverTipHost()
{
    page_ = std::make_unique<Page>();
    tip_ = page_->add<Tooltip>();
    tip_->setMaxWidth(kMaxTipWidth);
}

HoverTipHost::~HoverTipHost()
{
    hide();
}

bool HoverTipHost::present(const std::wstring& text, float scale, float x, float y)
{
    if (page_ == nullptr || tip_ == nullptr || scale <= 0.0f) {
        return false;
    }
    tip_->setText(text);
    const Size pref = tip_->preferredSize();
    const float width = std::max(16.0f, std::ceil(pref.width));
    const float height = std::max(16.0f, std::ceil(pref.height));

    if (!host_) {
        platform::WindowDesc desc;
        desc.width = width;
        desc.height = height;
        desc.margin = 0.0f;
        desc.topMost = true;
        desc.noActivate = true;
        desc.toolWindow = true;
        desc.draggable = false;
        desc.snapToWorkArea = false;
        desc.quitOnDestroy = false;
        desc.title.clear();
        host_ = std::make_unique<platform::WindowHost>(desc);
        host_->setRoot(page_.get());
        if (!host_->create()) {
            host_.reset();
            return false;
        }
        lastWidth_ = width;
        lastHeight_ = height;
    } else if (std::abs(lastWidth_ - width) > 0.5f || std::abs(lastHeight_ - height) > 0.5f) {
        host_->resize(width, height);
        lastWidth_ = width;
        lastHeight_ = height;
    }
    tip_->setBounds(Rect{ 0.0f, 0.0f, width, height });

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    const float physicalW = width * scale;
    const float physicalH = height * scale;
    x = std::clamp(x, static_cast<float>(workArea.left),
                   std::max(static_cast<float>(workArea.left), static_cast<float>(workArea.right) - physicalW));
    y = std::clamp(y, static_cast<float>(workArea.top),
                   std::max(static_cast<float>(workArea.top), static_cast<float>(workArea.bottom) - physicalH));
    host_->moveTo(x, y);
    host_->show();
    visible_ = true;
    return true;
}

void HoverTipHost::show(const std::wstring& text, const Rect& anchor, float scale)
{
    if (page_ == nullptr || tip_ == nullptr || scale <= 0.0f) {
        return;
    }
    tip_->setText(text);
    const Size pref = tip_->preferredSize();
    const float width = std::max(16.0f, std::ceil(pref.width));
    const float height = std::max(16.0f, std::ceil(pref.height));
    const float physicalW = width * scale;
    const float physicalH = height * scale;

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    float x = anchor.x + (anchor.width - physicalW) * 0.5f;
    float y = anchor.bottom() + kAnchorGap * scale;
    if (y + physicalH > static_cast<float>(workArea.bottom)) {
        y = anchor.y - kAnchorGap * scale - physicalH;
    }
    present(text, scale, x, y);
}

void HoverTipHost::showBeside(const std::wstring& text, const Rect& anchor, float scale, const Rect& panel,
                              bool preferLeft)
{
    if (page_ == nullptr || tip_ == nullptr || scale <= 0.0f) {
        return;
    }
    tip_->setText(text);
    const Size pref = tip_->preferredSize();
    const float width = std::max(16.0f, std::ceil(pref.width));
    const float height = std::max(16.0f, std::ceil(pref.height));
    const float physicalW = width * scale;
    const float physicalH = height * scale;

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    float x = preferLeft ? panel.x - physicalW - kPanelGap * scale : panel.right() + kPanelGap * scale;
    if (preferLeft && x < static_cast<float>(workArea.left)) {
        x = panel.right() + kPanelGap * scale;
    } else if (!preferLeft && x + physicalW > static_cast<float>(workArea.right)) {
        x = panel.x - physicalW - kPanelGap * scale;
    }
    float y = anchor.y + (anchor.height - physicalH) * 0.5f;
    present(text, scale, x, y);
}

void HoverTipHost::hide()
{
    if (host_) {
        host_->hide();
    }
    visible_ = false;
}

} // namespace ui::ext