#include "theme/tokens.h"

#include <cstdint>

namespace ui::theme {
namespace {

std::uint8_t clampAlpha(float value)
{
    if (value <= 0.0f) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return static_cast<std::uint8_t>(value);
}

Tokens makeTokens()
{
    Tokens t;
    // Glass surfaces: opacity 38% by default, k = 0.5 for the resident home panel.
    t.glassTop = glassTopColor(38.0f);
    t.glassBot = glassBottomColor(38.0f);
    t.pageGlassTop = pageGlassTopColor(38.0f);
    t.pageGlassBot = pageGlassBottomColor(38.0f);

    // Text (old Theme colors).
    t.textPrimary = Color::rgb(0xF2, 0xF5, 0xF9);
    t.textSecondary = Color::rgb(0xE8, 0xEE, 0xF6);
    t.textTertiary = Color::rgb(0xCF, 0xD8, 0xE4);
    t.textOnAccent = Color::rgb(0xFF, 0xFF, 0xFF);
    t.textDisabled = Color::rgba(0xFF, 0xFF, 0xFF, 94);

    // Accent (old Theme ACCENT / ACCENT_SOFT / SELECT_BG).
    t.accent = Color::rgb(96, 150, 220);
    t.accentHover = Color::rgb(116, 166, 232);
    t.accentPressed = Color::rgb(78, 130, 200);
    t.accentSoft = Color::rgba(130, 170, 225, 45);
    t.selectBg = Color::rgba(200, 220, 245, 45);
    t.focusRing = Color::rgba(96, 150, 220, 150);
    t.danger = Color::rgb(236, 98, 98);
    t.dangerHover = Color::rgb(245, 120, 120);

    // Control surfaces: translucent white layers over the dark glass.
    t.controlBg = Color::rgba(255, 255, 255, 13);
    t.controlBgHover = Color::rgba(255, 255, 255, 28);
    t.controlBgPressed = Color::rgba(255, 255, 255, 8);
    t.itemHoverBg = Color::rgba(255, 255, 255, 46);
    t.controlBorder = Color::rgba(255, 255, 255, 28);
    t.controlBorderHover = Color::rgba(255, 255, 255, 62);
    t.controlDisabledBg = Color::rgba(255, 255, 255, 8);
    t.cardBg = Color::rgba(255, 255, 255, 16);
    t.cardBorder = Color::rgba(255, 255, 255, 24);
    t.divider = Color::rgba(255, 255, 255, 26);
    t.tooltipBg = Color::rgba(24, 30, 44, 242);
    t.tooltipBorder = Color::rgba(255, 255, 255, 40);
    t.trackBg = Color::rgba(255, 255, 255, 28);
    t.overlayDim = Color::rgba(0, 0, 0, 90);

    t.fontFamily = L"Microsoft YaHei";
    t.clockFamily = L"Segoe UI Light";
    return t;
}

} // namespace

const Tokens& tokens()
{
    static const Tokens instance = makeTokens();
    return instance;
}

Color glassTopColor(float opacity, float k)
{
    const float t = opacity / 100.0f;
    const float alpha = 255.0f * (1.0f - t) * k;
    return Color(clampAlpha(alpha * 1.06f), 26, 40, 66);
}

Color glassBottomColor(float opacity, float k)
{
    const float t = opacity / 100.0f;
    const float alpha = 255.0f * (1.0f - t) * k;
    return Color(clampAlpha(alpha * 0.94f), 36, 52, 82);
}

Color pageGlassTopColor(float opacity)
{
    // Feature windows read as near-solid dark glass (legacy intent: "接近实心，仍留一丝玻璃感"),
    // so white desktop/app windows behind them never wash out text readability.
    const float t = opacity / 100.0f;
    const float alpha = 255.0f * (1.0f - t) * 1.66f;
    return Color(clampAlpha(alpha * 1.06f), 54, 70, 98);
}

Color pageGlassBottomColor(float opacity)
{
    const float t = opacity / 100.0f;
    const float alpha = 255.0f * (1.0f - t) * 1.66f;
    return Color(clampAlpha(alpha * 0.94f), 44, 60, 86);
}

} // namespace ui::theme