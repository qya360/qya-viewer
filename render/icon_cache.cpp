#include "render/icon_cache.h"

#include <windows.h>
#include <gdiplus.h>

#include <cmath>
#include <map>
#include <memory>

namespace ui::render {
namespace {

constexpr double kPi = 3.14159265358979323846;

bool readNumber(const wchar_t*& p, float& value)
{
    while (*p == L' ' || *p == L',' || *p == L'\n' || *p == L'\r' || *p == L'\t') {
        ++p;
    }
    if (*p == L'\0') {
        return false;
    }
    wchar_t* end = nullptr;
    value = wcstof(p, &end);
    if (end == p) {
        return false;
    }
    p = end;
    return true;
}

double vectorAngle(double ux, double uy, double vx, double vy)
{
    const double length = std::sqrt(ux * ux + uy * uy) * std::sqrt(vx * vx + vy * vy);
    if (length < 1e-12) {
        return 0.0;
    }
    double c = (ux * vx + uy * vy) / length;
    if (c > 1.0) {
        c = 1.0;
    }
    if (c < -1.0) {
        c = -1.0;
    }
    const double angle = std::acos(c);
    return (ux * vy - uy * vx) < 0.0 ? -angle : angle;
}

// Minimal SVG path parser covering M L H V C S Q T A Z (absolute and relative).
void parsePath(Gdiplus::GraphicsPath& path, const wchar_t* d)
{
    if (d == nullptr) {
        return;
    }
    const wchar_t* p = d;
    float cx = 0.0f, cy = 0.0f, sx = 0.0f, sy = 0.0f;
    float prevC2x = 0.0f, prevC2y = 0.0f;
    bool hasCubic = false;
    wchar_t command = 0;

    while (*p != L'\0') {
        while (*p == L' ' || *p == L',' || *p == L'\n' || *p == L'\r' || *p == L'\t') {
            ++p;
        }
        if (*p == L'\0') {
            break;
        }
        const wchar_t c = *p;
        if ((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z')) {
            command = c;
            ++p;
        } else if (command == 0) {
            ++p;
            continue;
        }
        const bool relative = command >= L'a' && command <= L'z';
        const wchar_t upper = static_cast<wchar_t>(relative ? command - 32 : command);

        switch (upper) {
        case L'M': {
            float x = 0.0f, y = 0.0f;
            if (!readNumber(p, x) || !readNumber(p, y)) {
                break;
            }
            if (relative) {
                x += cx;
                y += cy;
            }
            cx = sx = x;
            cy = sy = y;
            hasCubic = false;
            path.StartFigure();
            command = relative ? L'l' : L'L';
            break;
        }
        case L'L': {
            float x = 0.0f, y = 0.0f;
            if (!readNumber(p, x) || !readNumber(p, y)) {
                break;
            }
            if (relative) {
                x += cx;
                y += cy;
            }
            path.AddLine(cx, cy, x, y);
            cx = x;
            cy = y;
            hasCubic = false;
            break;
        }
        case L'H': {
            float x = 0.0f;
            if (!readNumber(p, x)) {
                break;
            }
            if (relative) {
                x += cx;
            }
            path.AddLine(cx, cy, x, cy);
            cx = x;
            hasCubic = false;
            break;
        }
        case L'V': {
            float y = 0.0f;
            if (!readNumber(p, y)) {
                break;
            }
            if (relative) {
                y += cy;
            }
            path.AddLine(cx, cy, cx, y);
            cy = y;
            hasCubic = false;
            break;
        }
        case L'C': {
            float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f, x = 0.0f, y = 0.0f;
            if (!readNumber(p, x1) || !readNumber(p, y1) || !readNumber(p, x2) || !readNumber(p, y2) ||
                !readNumber(p, x) || !readNumber(p, y)) {
                break;
            }
            if (relative) {
                x1 += cx;
                y1 += cy;
                x2 += cx;
                y2 += cy;
                x += cx;
                y += cy;
            }
            path.AddBezier(cx, cy, x1, y1, x2, y2, x, y);
            cx = x;
            cy = y;
            prevC2x = x2;
            prevC2y = y2;
            hasCubic = true;
            break;
        }
        case L'S': {
            float x2 = 0.0f, y2 = 0.0f, x = 0.0f, y = 0.0f;
            if (!readNumber(p, x2) || !readNumber(p, y2) || !readNumber(p, x) || !readNumber(p, y)) {
                break;
            }
            if (relative) {
                x2 += cx;
                y2 += cy;
                x += cx;
                y += cy;
            }
            const float x1 = hasCubic ? (2.0f * cx - prevC2x) : cx;
            const float y1 = hasCubic ? (2.0f * cy - prevC2y) : cy;
            path.AddBezier(cx, cy, x1, y1, x2, y2, x, y);
            cx = x;
            cy = y;
            prevC2x = x2;
            prevC2y = y2;
            hasCubic = true;
            break;
        }
        case L'Q': {
            float qx = 0.0f, qy = 0.0f, x = 0.0f, y = 0.0f;
            if (!readNumber(p, qx) || !readNumber(p, qy) || !readNumber(p, x) || !readNumber(p, y)) {
                break;
            }
            if (relative) {
                qx += cx;
                qy += cy;
                x += cx;
                y += cy;
            }
            const float c1x = cx + 2.0f / 3.0f * (qx - cx);
            const float c1y = cy + 2.0f / 3.0f * (qy - cy);
            const float c2x = x + 2.0f / 3.0f * (qx - x);
            const float c2y = y + 2.0f / 3.0f * (qy - y);
            path.AddBezier(cx, cy, c1x, c1y, c2x, c2y, x, y);
            cx = x;
            cy = y;
            prevC2x = qx;
            prevC2y = qy;
            hasCubic = true;
            break;
        }
        case L'T': {
            float x = 0.0f, y = 0.0f;
            if (!readNumber(p, x) || !readNumber(p, y)) {
                break;
            }
            if (relative) {
                x += cx;
                y += cy;
            }
            const float qx = hasCubic ? (2.0f * cx - prevC2x) : cx;
            const float qy = hasCubic ? (2.0f * cy - prevC2y) : cy;
            const float c1x = cx + 2.0f / 3.0f * (qx - cx);
            const float c1y = cy + 2.0f / 3.0f * (qy - cy);
            const float c2x = x + 2.0f / 3.0f * (qx - x);
            const float c2y = y + 2.0f / 3.0f * (qy - y);
            path.AddBezier(cx, cy, c1x, c1y, c2x, c2y, x, y);
            cx = x;
            cy = y;
            prevC2x = qx;
            prevC2y = qy;
            hasCubic = true;
            break;
        }
        case L'A': {
            float rx = 0.0f, ry = 0.0f, rotation = 0.0f, large = 0.0f, sweep = 0.0f, x = 0.0f, y = 0.0f;
            if (!readNumber(p, rx) || !readNumber(p, ry) || !readNumber(p, rotation) || !readNumber(p, large) ||
                !readNumber(p, sweep) || !readNumber(p, x) || !readNumber(p, y)) {
                break;
            }
            if (relative) {
                x += cx;
                y += cy;
            }
            rx = std::fabs(rx);
            ry = std::fabs(ry);
            if (rx < 1e-6f || ry < 1e-6f) {
                cx = x;
                cy = y;
                hasCubic = false;
                break;
            }
            const double phi = rotation * kPi / 180.0;
            const double cosPhi = std::cos(phi);
            const double sinPhi = std::sin(phi);
            const double dx = (cx - x) / 2.0;
            const double dy = (cy - y) / 2.0;
            const double x1p = cosPhi * dx + sinPhi * dy;
            const double y1p = -sinPhi * dx + cosPhi * dy;
            const double lambda = x1p * x1p / (rx * rx) + y1p * y1p / (ry * ry);
            if (lambda > 1.0) {
                const double s = std::sqrt(lambda);
                rx *= static_cast<float>(s);
                ry *= static_cast<float>(s);
            }
            const double numerator = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p;
            const double denominator = rx * rx * y1p * y1p + ry * ry * x1p * x1p;
            const double coef = (large == sweep ? -1.0 : 1.0) * std::sqrt(denominator > 0.0 ? numerator / denominator : 0.0);
            const double cxp = coef * (rx * y1p / ry);
            const double cyp = coef * (-ry * x1p / rx);
            const double arcCx = cosPhi * cxp - sinPhi * cyp + (cx + x) / 2.0;
            const double arcCy = sinPhi * cxp + cosPhi * cyp + (cy + y) / 2.0;
            const double ux = (x1p - cxp) / rx;
            const double uy = (y1p - cyp) / ry;
            const double vx = (-x1p - cxp) / rx;
            const double vy = (-y1p - cyp) / ry;
            const double start = vectorAngle(1.0, 0.0, ux, uy);
            double delta = vectorAngle(ux, uy, vx, vy);
            if (!sweep && delta > 0.0) {
                delta -= 2.0 * kPi;
            }
            if (sweep && delta < 0.0) {
                delta += 2.0 * kPi;
            }
            path.AddArc(static_cast<float>(arcCx - rx), static_cast<float>(arcCy - ry), static_cast<float>(2.0 * rx),
                        static_cast<float>(2.0 * ry), static_cast<float>(start * 180.0 / kPi),
                        static_cast<float>(delta * 180.0 / kPi));
            cx = x;
            cy = y;
            hasCubic = false;
            break;
        }
        case L'Z': {
            path.CloseFigure();
            cx = sx;
            cy = sy;
            hasCubic = false;
            command = relative ? L'm' : L'M';
            break;
        }
        default:
            ++p;
            break;
        }
    }
}

std::map<std::wstring, std::unique_ptr<Gdiplus::GraphicsPath>>& store()
{
    static std::map<std::wstring, std::unique_ptr<Gdiplus::GraphicsPath>> cache;
    return cache;
}

} // namespace

void* iconPath(const std::wstring& svgPath)
{
    auto& cache = store();
    auto it = cache.find(svgPath);
    if (it != cache.end()) {
        return it->second.get();
    }
    auto created = std::make_unique<Gdiplus::GraphicsPath>();
    parsePath(*created, svgPath.c_str());
    Gdiplus::GraphicsPath* raw = created.get();
    cache.emplace(svgPath, std::move(created));
    return raw;
}

void clearIconCache()
{
    store().clear();
}

} // namespace ui::render