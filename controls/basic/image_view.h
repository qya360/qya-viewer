#pragma once

#include <memory>

#include "base/widget.h"

namespace ui {

class Image;

// Draws a bitmap inside the control bounds while keeping its aspect ratio.
// Used for product/brand artwork that is shipped as PNG instead of an SVG path.
class ImageView : public Widget {
public:
    explicit ImageView(std::shared_ptr<const Image> image = nullptr);

    void setImage(std::shared_ptr<const Image> image);
    const std::shared_ptr<const Image>& image() const { return image_; }
    void setPreferredSize(float width, float height);

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    std::shared_ptr<const Image> image_;
    Size preferred_{ 0.0f, 0.0f };
};

} // namespace ui