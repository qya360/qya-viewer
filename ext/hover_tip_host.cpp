#include "ext/hover_tip_host.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <utility>

#include "base/page.h"
#include "controls/feedback/tooltip.h"
#include "window/window_host.h"
#include "theme/tokens.h"

namespace ui::ext {

namespace {
constexpr float kMaxTipWidth = 300.0f;
constexpr float kAnchorGap = 8.0f;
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

void HoverTipHost::show(const std::wstring& text, const Rect& anchor, float scale)
{
    if (page_ == nullptr || tip_ == nullptr || scale <= 0.0f) {
        return;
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
            return;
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
    float x = anchor.x + (anchor.width - physicalW) * 0.5f;
    float y = anchor.bottom() + kAnchorGap * scale;
    if (y + physicalH > static_cast<float>(workArea.bottom)) {
        y = anchor.y - kAnchorGap * scale - physicalH;
    }
    x = std::clamp(x, static_cast<float>(workArea.left),
                   std::max(static_cast<float>(workArea.left), static_cast<float>(workArea.right) - physicalW));
    y = std::clamp(y, static_cast<float>(workArea.top),
                   std::max(static_cast<float>(workArea.top), static_cast<float>(workArea.bottom) - physicalH));
    host_->moveTo(x, y);
    host_->show();
    visible_ = true;
}

void HoverTipHost::hide()
{
    if (host_) {
        host_->hide();
    }
    visible_ = false;
}

} // namespace ui::ext