#pragma once

namespace ui {

class Painter;
struct Rect;

namespace render {

// Shared surface painting used by popup-family controls so their visuals stay identical.
void paintPopupPanel(Painter& painter, const Rect& rect);
void paintBubble(Painter& painter, const Rect& rect);

// Draws a vertical scrollbar thumb inside `track` for the given scroll metrics.
// When content fits (no scrolling) nothing is drawn.
void paintVerticalScrollbar(Painter& painter, const Rect& track, float offset, float contentHeight,
                            float viewportHeight);

} // namespace render
} // namespace ui