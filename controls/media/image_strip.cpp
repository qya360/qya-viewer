#include "controls/media/image_strip.h"

#include <algorithm>
#include <utility>

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kTileHeight = 34.0f;
constexpr float kTileWidth = 64.0f;
constexpr float kGap = 6.0f;
constexpr float kPad = 4.0f;
} // namespace

ImageStrip::ImageStrip()
{
    placeholder_ = L"暂无图片";
}

void ImageStrip::setImages(std::vector<std::wstring> paths)
{
    paths_ = std::move(paths);
    images_.clear();
    images_.reserve(paths_.size());
    for (const std::wstring& path : paths_) {
        images_.push_back(Image::fromFile(path));
    }
    if (selected_ >= static_cast<int>(images_.size())) {
        selected_ = static_cast<int>(images_.size()) - 1;
    }
    invalidate();
}

void ImageStrip::setSelectedIndex(int index)
{
    const int clamped = index >= 0 && index < static_cast<int>(images_.size()) ? index : -1;
    if (selected_ == clamped) {
        return;
    }
    selected_ = clamped;
    invalidate();
}

void ImageStrip::clearSelection()
{
    setSelectedIndex(-1);
}

void ImageStrip::setOnSelectionChanged(std::function<void(int)> callback)
{
    onSelectionChanged_ = std::move(callback);
}

void ImageStrip::setPlaceholder(std::wstring text)
{
    placeholder_ = std::move(text);
    invalidate();
}

Size ImageStrip::preferredSize() const
{
    return Size{ 240.0f, kTileHeight + kPad * 2.0f };
}

int ImageStrip::indexAt(float x) const
{
    const float rel = x - kPad;
    if (rel < 0.0f) {
        return -1;
    }
    const float stride = kTileWidth + kGap;
    const int index = static_cast<int>(rel / stride);
    const float within = rel - static_cast<float>(index) * stride;
    if (index < 0 || index >= static_cast<int>(images_.size()) || within > kTileWidth) {
        return -1;
    }
    const int visible = std::max(1, static_cast<int>((width() - kPad * 2.0f + kGap) / stride));
    return index < visible ? index : -1;
}

void ImageStrip::onMouseDown(Event& event)
{
    if (event.button != MouseButton::Left) {
        return;
    }
    const int index = indexAt(event.x);
    if (index >= 0) {
        selected_ = index;
        invalidate();
        if (onSelectionChanged_) {
            onSelectionChanged_(selected_);
        }
    }
    event.handled = true;
}

void ImageStrip::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    painter.fillRoundRect(rect, t.radiusDefault, t.controlBg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault,
                            t.controlBorder, 1.0f);
    if (images_.empty()) {
        if (!placeholder_.empty()) {
            painter.drawText(placeholder_, Rect{ kPad, 0.0f, width() - kPad * 2.0f, height() }, t.textTertiary,
                             10.5f, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
        }
        return;
    }
    painter.save();
    painter.clipRect(Rect{ 0.0f, 0.0f, width(), height() });
    for (std::size_t i = 0; i < images_.size(); ++i) {
        const float x = kPad + static_cast<float>(i) * (kTileWidth + kGap);
        if (x >= width()) {
            break;
        }
        const Rect tile{ x, kPad, kTileWidth, kTileHeight };
        painter.fillRoundRect(tile, 4.0f, t.controlBgHover);
        const bool selected = static_cast<int>(i) == selected_;
        const auto& image = images_[i];
        if (image && image->valid() && image->width() > 0 && image->height() > 0) {
            const float scale = std::min(tile.width / static_cast<float>(image->width()),
                                         tile.height / static_cast<float>(image->height()));
            const float w = static_cast<float>(image->width()) * scale;
            const float h = static_cast<float>(image->height()) * scale;
            const Rect dest{ tile.x + (tile.width - w) * 0.5f, tile.y + (tile.height - h) * 0.5f, w, h };
            painter.drawImage(image, dest);
        } else {
            painter.drawText(L"图片", tile, t.textTertiary, 9.5f, FontWeight::Regular, TextAlign::Center,
                             TextVAlign::Middle, true);
        }
        painter.strokeRoundRect(Rect::fromLTRB(tile.x + 0.5f, tile.y + 0.5f, tile.x + tile.width - 0.5f,
                                               tile.y + tile.height - 0.5f),
                                4.0f, selected ? t.accent : t.controlBorder, selected ? 2.0f : 1.0f);
    }
    painter.restore();
}

} // namespace ui