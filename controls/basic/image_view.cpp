#include "controls/basic/image_view.h"

#include <algorithm>
#include <utility>

#include "render/image.h"
#include "render/painter.h"

namespace ui {

ImageView::ImageView(std::shared_ptr<const Image> image) : image_(std::move(image))
{
    setHitTransparent(true);
}

void ImageView::setImage(std::shared_ptr<const Image> image)
{
    image_ = std::move(image);
    invalidate();
}

void ImageView::setPreferredSize(float width, float height)
{
    preferred_ = Size{ width, height };
    invalidate();
}

Size ImageView::preferredSize() const
{
    if (preferred_.width > 0.0f && preferred_.height > 0.0f) {
        return preferred_;
    }
    if (image_ && image_->valid()) {
        return Size{ static_cast<float>(image_->width()), static_cast<float>(image_->height()) };
    }
    return Size{ 0.0f, 0.0f };
}

void ImageView::paintSelf(Painter& painter)
{
    if (!image_ || !image_->valid()) {
        return;
    }
    const Rect area = Rect{ 0.0f, 0.0f, width(), height() }.inset(padding());
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return;
    }
    const float imageW = static_cast<float>(image_->width());
    const float imageH = static_cast<float>(image_->height());
    if (imageW <= 0.0f || imageH <= 0.0f) {
        return;
    }
    const float scale = std::min(area.width / imageW, area.height / imageH);
    const float drawW = imageW * scale;
    const float drawH = imageH * scale;
    const Rect target{ area.x + (area.width - drawW) * 0.5f, area.y + (area.height - drawH) * 0.5f, drawW, drawH };
    painter.drawImage(image_, target);
}

} // namespace ui