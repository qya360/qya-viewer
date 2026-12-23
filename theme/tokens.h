#pragma once

#include <string>

#include "base/color.h"

namespace ui::theme {

// Single source of truth for design tokens. Controls read colors, fonts, radii and
// spacing from here; they never hard-code values.
struct Tokens {
    // Window glass surfaces (values carried over from the approved kui look).
    Color glassTop;
    Color glassBot;
    Color pageGlassTop;
    Color pageGlassBot;
    float glassRadius = 8.0f;
    float windowMargin = 0.0f; // kept for compatibility; windows match their visible content bounds

    // Text.
    Color textPrimary;
    Color textSecondary;
    Color textTertiary;
    Color textOnAccent;
    Color textDisabled;

    // Accent and semantic colors.
    Color accent;
    Color accentHover;
    Color accentPressed;
    Color accentSoft;
    Color selectBg;
    Color focusRing;
    Color danger;
    Color dangerHover;

    // Control surfaces.
    Color controlBg;
    Color controlBgHover;
    Color controlBgPressed;
    Color itemHoverBg;
    Color controlBorder;
    Color controlBorderHover;
    Color controlDisabledBg;
    Color cardBg;
    Color cardBorder;
    Color divider;
    Color tooltipBg;
    Color tooltipBorder;
    Color trackBg;
    Color overlayDim;

    // Metrics (logical pixels).
    float radiusSmall = 4.0f;
    float radiusDefault = 6.0f;
    float radiusLarge = 8.0f;
    float fontSizeSmall = 11.0f;
    float fontSizeBase = 12.0f;
    float fontSizeMedium = 14.0f;
    float fontSizeItem = 13.0f;
    float fontSizeLarge = 16.0f;
    float fontSizeTitle = 18.0f;
    float spacingXs = 4.0f;
    float spacingSm = 8.0f;
    float spacingMd = 12.0f;
    float spacingLg = 16.0f;
    float spacingXl = 20.0f;
    float controlHeight = 30.0f;
    float controlPaddingX = 12.0f;
    float iconSize = 16.0f;
    float iconStroke = 1.5f;
    // Shared metrics for data views and navigation controls (logical px).
    float itemHeight = 32.0f;
    float headerHeight = 30.0f;
    float scrollbarWidth = 8.0f;
    float gridCellWidth = 96.0f;
    float gridCellHeight = 84.0f;
    float calendarCellHeight = 30.0f;
    float navItemHeight = 36.0f;
    float toolbarHeight = 40.0f;
    float tabHeight = 36.0f;

    std::wstring fontFamily;
    std::wstring clockFamily;
};

const Tokens& tokens();

// Old kui alpha formulas, kept verbatim so the glass look matches.
Color glassTopColor(float opacity, float k = 0.5f);
Color glassBottomColor(float opacity, float k = 0.5f);
Color pageGlassTopColor(float opacity);
Color pageGlassBottomColor(float opacity);

} // namespace ui::theme