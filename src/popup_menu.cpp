#include "popup_menu.h"

#include <windowsx.h>
#include <dwmapi.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>

namespace {

constexpr wchar_t kMenuClassName[] = L"Aetherium3DScrollPopupMenu";
constexpr UINT_PTR kTimerAutoScroll = 1;
constexpr UINT_PTR kTimerSubmenuOpen = 2;
constexpr UINT_PTR kTimerSubmenuClose = 3;

struct MenuItem {
    std::wstring text;
    UINT id = 0;
    bool isSeparator = false;
    bool isChecked = false;
    bool isDisabled = false;
    bool hasSubmenu = false;
    std::vector<MenuItem> submenu;

    // Computed layout inside panel content space (0 .. totalContentH)
    int y = 0;
    int h = 0;
};

struct MenuPanel;

struct PopupContext {
    HWND ownerHwnd = nullptr;
    UINT dpi = 96;
    HFONT font = nullptr;
    std::vector<MenuPanel*> panels;
    int resultCmd = 0;
    bool done = false;
    bool lmbPressedInside = false;
    bool rmbPressedInside = false;

    int Scale(int px) const {
        return MulDiv(px, static_cast<int>(dpi), 96);
    }
    float ScaleF(float px) const {
        return px * (static_cast<float>(dpi) / 96.0f);
    }
};

struct MenuPanel {
    PopupContext* ctx = nullptr;
    HWND hwnd = nullptr;
    std::vector<MenuItem> items;
    int parentPanelIdx = -1;
    int parentItemIdx = -1;

    int width = 0;
    int height = 0;
    int totalContentH = 0;
    int padY = 0;
    int itemH = 0;
    int sepH = 0;
    int checkColW = 0;
    int subArrowColW = 0;
    int scrollbarW = 0;

    bool scrollable = false;
    int topBarH = 0;
    int botBarH = 0;
    int viewportH = 0;
    int scrollY = 0;
    int maxScroll = 0;
    int wheelAccum = 0;

    int hoveredItem = -1;
    int openChildItem = -1;
    int pendingSubmenuItem = -1;
    int hoverZone = 0;      // 0 = content, -1 = top bar, +1 = bottom bar
    int autoScrollDir = 0;  // -1 = up, +1 = down

    // Double-buffered 32-bit top-down DIB
    HDC memDC = nullptr;
    HBITMAP dibBmp = nullptr;
    HBITMAP oldBmp = nullptr;
    std::uint32_t* dibPixels = nullptr;
    int dibW = 0;
    int dibH = 0;

    ~MenuPanel() {
        DestroyResources();
    }

    void DestroyResources() {
        if (memDC) {
            if (oldBmp) {
                SelectObject(memDC, oldBmp);
                oldBmp = nullptr;
            }
            if (dibBmp) {
                DeleteObject(dibBmp);
                dibBmp = nullptr;
            }
            DeleteDC(memDC);
            memDC = nullptr;
            dibPixels = nullptr;
            dibW = 0;
            dibH = 0;
        }
        if (hwnd && IsWindow(hwnd)) {
            KillTimer(hwnd, kTimerAutoScroll);
            KillTimer(hwnd, kTimerSubmenuOpen);
            KillTimer(hwnd, kTimerSubmenuClose);
            DestroyWindow(hwnd);
            hwnd = nullptr;
        }
    }

    void EnsureDib(HDC refDC, int w, int h) {
        if (memDC && dibW == w && dibH == h) return;
        if (memDC) {
            if (oldBmp) {
                SelectObject(memDC, oldBmp);
                oldBmp = nullptr;
            }
            if (dibBmp) {
                DeleteObject(dibBmp);
                dibBmp = nullptr;
            }
            DeleteDC(memDC);
            memDC = nullptr;
            dibPixels = nullptr;
        }

        memDC = CreateCompatibleDC(refDC);
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h; // top-down
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        dibBmp = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (dibBmp && bits) {
            oldBmp = static_cast<HBITMAP>(SelectObject(memDC, dibBmp));
            dibPixels = static_cast<std::uint32_t*>(bits);
            dibW = w;
            dibH = h;
        }
    }

    int ContentTop() const { return 1 + (scrollable ? topBarH : 0); }
    int ContentBottom() const { return height - 1 - (scrollable ? botBarH : 0); }

    bool CanScrollUp() const { return scrollable && scrollY > 0; }
    bool CanScrollDown() const { return scrollable && scrollY < maxScroll; }

    bool ClampScroll() {
        int prev = scrollY;
        if (!scrollable || maxScroll <= 0) {
            scrollY = 0;
        } else {
            scrollY = std::clamp(scrollY, 0, maxScroll);
        }
        return scrollY != prev;
    }
};

inline std::uint32_t MakePixel(int r, int g, int b) {
    return (0xFFu << 24) |
           (static_cast<std::uint32_t>(std::clamp(r, 0, 255)) << 16) |
           (static_cast<std::uint32_t>(std::clamp(g, 0, 255)) << 8) |
           static_cast<std::uint32_t>(std::clamp(b, 0, 255));
}

inline void BlendPixel(std::uint32_t* pixels, int stride, int w, int h, int x, int y,
                       int r, int g, int b, float alpha) {
    if (!pixels || x < 0 || x >= w || y < 0 || y >= h || alpha <= 0.0f) return;
    float a = std::clamp(alpha, 0.0f, 1.0f);
    std::uint32_t dst = pixels[y * stride + x];
    int dr = static_cast<int>((dst >> 16) & 0xFFu);
    int dg = static_cast<int>((dst >> 8) & 0xFFu);
    int db = static_cast<int>(dst & 0xFFu);

    int nr = static_cast<int>(std::lround(dr * (1.0f - a) + r * a));
    int ng = static_cast<int>(std::lround(dg * (1.0f - a) + g * a));
    int nb = static_cast<int>(std::lround(db * (1.0f - a) + b * a));
    pixels[y * stride + x] = MakePixel(nr, ng, nb);
}

void FillRectPixels(std::uint32_t* pixels, int w, int h, int x0, int y0, int x1, int y1,
                    int r, int g, int b) {
    if (!pixels) return;
    x0 = std::max(0, x0);
    y0 = std::max(0, y0);
    x1 = std::min(w, x1);
    y1 = std::min(h, y1);
    std::uint32_t col = MakePixel(r, g, b);
    for (int y = y0; y < y1; ++y) {
        std::uint32_t* row = pixels + y * w;
        for (int x = x0; x < x1; ++x) {
            row[x] = col;
        }
    }
}

void FillVGradientPixels(std::uint32_t* pixels, int w, int h, int x0, int y0, int x1, int y1,
                         int r0, int g0, int b0, int r1, int g1, int b1) {
    if (!pixels) return;
    x0 = std::max(0, x0);
    y0 = std::max(0, y0);
    x1 = std::min(w, x1);
    y1 = std::min(h, y1);
    int span = std::max(1, y1 - y0 - 1);
    for (int y = y0; y < y1; ++y) {
        float t = static_cast<float>(y - y0) / static_cast<float>(span);
        int r = static_cast<int>(std::lround(r0 + (r1 - r0) * t));
        int g = static_cast<int>(std::lround(g0 + (g1 - g0) * t));
        int b = static_cast<int>(std::lround(b0 + (b1 - b0) * t));
        std::uint32_t col = MakePixel(r, g, b);
        std::uint32_t* row = pixels + y * w;
        for (int x = x0; x < x1; ++x) {
            row[x] = col;
        }
    }
}

// Compute distance from point (px, py) to segment (ax, ay)-(bx, by)
float DistPointToSegment(float px, float py, float ax, float ay, float bx, float by) {
    float vx = bx - ax;
    float vy = by - ay;
    float wx = px - ax;
    float wy = py - ay;
    float c1 = wx * vx + wy * vy;
    if (c1 <= 0.0f) return std::hypot(px - ax, py - ay);
    float c2 = vx * vx + vy * vy;
    if (c2 <= c1) return std::hypot(px - bx, py - by);
    float t = c1 / c2;
    float projX = ax + t * vx;
    float projY = ay + t * vy;
    return std::hypot(px - projX, py - projY);
}

void DrawAACheckmark(std::uint32_t* pixels, int w, int h, int clipTop, int clipBottom,
                     float cx, float cy, float size, int r, int g, int b) {
    float ax = cx - size * 0.42f;
    float ay = cy + size * 0.02f;
    float bx = cx - size * 0.10f;
    float by = cy + size * 0.36f;
    float dx = cx + size * 0.44f;
    float dy = cy - size * 0.34f;
    float halfThick = std::max(0.85f, size * 0.085f);

    int minX = std::max(1, static_cast<int>(std::floor(ax - halfThick - 1.5f)));
    int maxX = std::min(w - 1, static_cast<int>(std::ceil(dx + halfThick + 1.5f)));
    int minY = std::max(clipTop, static_cast<int>(std::floor(dy - halfThick - 1.5f)));
    int maxY = std::min(clipBottom, static_cast<int>(std::ceil(by + halfThick + 1.5f)));

    for (int y = minY; y < maxY; ++y) {
        for (int x = minX; x < maxX; ++x) {
            float px = static_cast<float>(x) + 0.5f;
            float py = static_cast<float>(y) + 0.5f;
            float d = std::min(
                DistPointToSegment(px, py, ax, ay, bx, by),
                DistPointToSegment(px, py, bx, by, dx, dy));
            float cov = std::clamp(halfThick + 0.65f - d, 0.0f, 1.0f);
            if (cov > 0.0f) {
                BlendPixel(pixels, w, w, h, x, y, r, g, b, cov);
            }
        }
    }
}

void DrawAARightTriangle(std::uint32_t* pixels, int w, int h, int clipTop, int clipBottom,
                         float leftX, float cy, float triW, float triH, int r, int g, int b) {
    float halfH = triH * 0.5f;
    float rightX = leftX + triW;
    int minX = std::max(1, static_cast<int>(std::floor(leftX - 1.0f)));
    int maxX = std::min(w - 1, static_cast<int>(std::ceil(rightX + 1.0f)));
    int minY = std::max(clipTop, static_cast<int>(std::floor(cy - halfH - 1.0f)));
    int maxY = std::min(clipBottom, static_cast<int>(std::ceil(cy + halfH + 1.0f)));

    for (int y = minY; y < maxY; ++y) {
        float py = static_cast<float>(y) + 0.5f;
        float dy = std::fabs(py - cy);
        if (dy > halfH + 0.75f) continue;
        float covY = std::clamp(halfH + 0.5f - dy, 0.0f, 1.0f);
        float maxEdgeX = leftX + triW * std::max(0.0f, 1.0f - dy / halfH);
        for (int x = minX; x < maxX; ++x) {
            float covX = std::clamp(std::min(static_cast<float>(x + 1), maxEdgeX) -
                                    std::max(static_cast<float>(x), leftX),
                                    0.0f, 1.0f);
            float cov = covX * covY;
            if (cov > 0.0f) {
                BlendPixel(pixels, w, w, h, x, y, r, g, b, cov);
            }
        }
    }
}

// Draws the full-width smooth analytically antialiased arrow polygon inside a scroll indicator bar.
// Top bar (isUp == true): flat full-width base at bottom, shoulders at x0/x1, center peak at top.
// Bottom bar (isUp == false): exact vertical mirror.
void DrawFullWidthIndicatorArrow(std::uint32_t* pixels, int w, int h,
                                 int barTop, int barH, bool isUp,
                                 const PopupContext& ctx,
                                 int r, int g, int b) {
    float x0 = ctx.ScaleF(8.0f);
    float x1 = static_cast<float>(w) - ctx.ScaleF(8.0f);
    if (x1 <= x0 + 4.0f) return;
    float cx = 0.5f * (x0 + x1);
    float halfSpan = std::max(1.0f, 0.5f * (x1 - x0));

    float yBase = isUp
        ? static_cast<float>(barTop + barH) - ctx.ScaleF(5.0f)
        : static_cast<float>(barTop) + ctx.ScaleF(5.0f);
    float yShoulder = isUp
        ? static_cast<float>(barTop + barH) - ctx.ScaleF(8.5f)
        : static_cast<float>(barTop) + ctx.ScaleF(8.5f);
    float yApex = isUp
        ? static_cast<float>(barTop) + ctx.ScaleF(4.0f)
        : static_cast<float>(barTop + barH) - ctx.ScaleF(4.0f);

    int minX = std::max(1, static_cast<int>(std::floor(x0 - 1.0f)));
    int maxX = std::min(w - 1, static_cast<int>(std::ceil(x1 + 1.0f)));
    int minY = std::max(barTop, 1);
    int maxY = std::min(barTop + barH, h - 1);

    for (int x = minX; x < maxX; ++x) {
        float px = static_cast<float>(x) + 0.5f;
        float covX = std::clamp(std::min(static_cast<float>(x + 1), x1) -
                                std::max(static_cast<float>(x), x0),
                                0.0f, 1.0f);
        if (covX <= 0.0f) continue;

        float t = std::clamp(1.0f - std::fabs(px - cx) / halfSpan, 0.0f, 1.0f);
        float ySlant = yShoulder + (yApex - yShoulder) * t;
        float yTop = isUp ? ySlant : yBase;
        float yBot = isUp ? yBase : ySlant;
        if (yBot < yTop) std::swap(yTop, yBot);

        for (int y = minY; y < maxY; ++y) {
            float covY = std::clamp(std::min(static_cast<float>(y + 1), yBot) -
                                    std::max(static_cast<float>(y), yTop),
                                    0.0f, 1.0f);
            float cov = covX * covY;
            if (cov > 0.0f) {
                BlendPixel(pixels, w, w, h, x, y, r, g, b, cov);
            }
        }
    }
}

void PaintMenuPanel(MenuPanel& panel) {
    if (!panel.hwnd || !IsWindow(panel.hwnd) || !panel.ctx) return;

    HDC hdc = GetDC(panel.hwnd);
    if (!hdc) return;

    const int w = panel.width;
    const int h = panel.height;
    panel.EnsureDib(hdc, w, h);
    if (!panel.memDC || !panel.dibPixels) {
        ReleaseDC(panel.hwnd, hdc);
        return;
    }

    const PopupContext& ctx = *panel.ctx;
    std::uint32_t* px = panel.dibPixels;

    // 1. Dark background fill
    FillRectPixels(px, w, h, 0, 0, w, h, 24, 27, 34);

    const int contentTop = panel.ContentTop();
    const int contentBottom = panel.ContentBottom();
    const int rightPad = panel.scrollable ? (panel.scrollbarW + ctx.Scale(4)) : ctx.Scale(4);

    // 2. Highlighted item background (clipped to content region)
    for (int i = 0; i < static_cast<int>(panel.items.size()); ++i) {
        const MenuItem& item = panel.items[i];
        if (item.isSeparator) continue;
        int iy0 = contentTop + item.y - panel.scrollY;
        int iy1 = iy0 + item.h;
        if (iy1 <= contentTop || iy0 >= contentBottom) continue;

        int cy0 = std::max(iy0, contentTop);
        int cy1 = std::min(iy1, contentBottom);

        bool isHovered = (i == panel.hoveredItem && !item.isDisabled);
        bool isOpenSub = (i == panel.openChildItem);

        if (isHovered || isOpenSub) {
            int hx0 = ctx.Scale(4);
            int hx1 = w - rightPad;
            if (isHovered) {
                FillRectPixels(px, w, h, hx0, cy0, hx1, cy1, 46, 98, 162);
            } else {
                FillRectPixels(px, w, h, hx0, cy0, hx1, cy1, 38, 56, 82);
            }
        }
    }

    // 3. Separator lines (clipped to content region)
    for (const MenuItem& item : panel.items) {
        if (!item.isSeparator) continue;
        int iy0 = contentTop + item.y - panel.scrollY;
        int midY = iy0 + item.h / 2;
        if (midY >= contentTop && midY < contentBottom) {
            FillRectPixels(px, w, h, ctx.Scale(10), midY, w - rightPad - ctx.Scale(4), midY + 1, 52, 58, 70);
        }
    }

    // 4. GDI Text pass (clipped to content region)
    int savedDC = SaveDC(panel.memDC);
    IntersectClipRect(panel.memDC, 1, contentTop, w - 1, contentBottom);
    SetBkMode(panel.memDC, TRANSPARENT);
    SelectObject(panel.memDC, ctx.font);

    const int textLeft = panel.checkColW + ctx.Scale(2);
    const int textRight = w - rightPad - panel.subArrowColW;

    for (int i = 0; i < static_cast<int>(panel.items.size()); ++i) {
        const MenuItem& item = panel.items[i];
        if (item.isSeparator) continue;

        int iy0 = contentTop + item.y - panel.scrollY;
        int iy1 = iy0 + item.h;
        if (iy1 <= contentTop || iy0 >= contentBottom) continue;

        bool isHovered = (i == panel.hoveredItem && !item.isDisabled);
        COLORREF textColor = item.isDisabled
            ? RGB(122, 130, 144)
            : (isHovered ? RGB(255, 255, 255) : RGB(228, 234, 244));
        SetTextColor(panel.memDC, textColor);

        RECT tr{ textLeft, iy0, textRight, iy1 };
        DrawTextW(panel.memDC, item.text.c_str(), static_cast<int>(item.text.size()), &tr,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    RestoreDC(panel.memDC, savedDC);

    // Flush GDI before writing directly to DIB pixels
    GdiFlush();

    // 5. Antialiased checkmarks & submenu arrows
    for (int i = 0; i < static_cast<int>(panel.items.size()); ++i) {
        const MenuItem& item = panel.items[i];
        if (item.isSeparator) continue;

        int iy0 = contentTop + item.y - panel.scrollY;
        int iy1 = iy0 + item.h;
        if (iy1 <= contentTop || iy0 >= contentBottom) continue;

        float cy = 0.5f * static_cast<float>(iy0 + iy1);
        bool isHovered = (i == panel.hoveredItem && !item.isDisabled);

        if (item.isChecked) {
            int cr = item.isDisabled ? 120 : (isHovered ? 240 : 110);
            int cg = item.isDisabled ? 128 : (isHovered ? 250 : 210);
            int cb = item.isDisabled ? 140 : 255;
            DrawAACheckmark(px, w, h, contentTop, contentBottom,
                            static_cast<float>(panel.checkColW) * 0.54f, cy,
                            ctx.ScaleF(12.0f), cr, cg, cb);
        }

        if (item.hasSubmenu) {
            int ar = item.isDisabled ? 120 : (isHovered ? 255 : 170);
            int ag = item.isDisabled ? 128 : (isHovered ? 255 : 190);
            int ab = item.isDisabled ? 140 : (isHovered ? 255 : 215);
            float triW = ctx.ScaleF(5.5f);
            float triH = ctx.ScaleF(9.5f);
            float leftX = static_cast<float>(w - rightPad - panel.subArrowColW / 2) - triW * 0.4f;
            DrawAARightTriangle(px, w, h, contentTop, contentBottom, leftX, cy, triW, triH, ar, ag, ab);
        }
    }

    // 6. Scrollbar & full-width top/bottom scroll indicator bars
    if (panel.scrollable) {
        // Subtle right-edge scrollbar track & proportional thumb
        int trackTop = contentTop + ctx.Scale(3);
        int trackBot = contentBottom - ctx.Scale(3);
        int trackH = std::max(1, trackBot - trackTop);
        int sbX0 = w - 1 - panel.scrollbarW;
        int sbX1 = w - 2;
        FillRectPixels(px, w, h, sbX0, trackTop, sbX1, trackBot, 32, 36, 46);

        if (panel.totalContentH > 0) {
            int thumbH = std::max(ctx.Scale(22),
                                  MulDiv(trackH, panel.viewportH, panel.totalContentH));
            thumbH = std::min(thumbH, trackH);
            int availTrack = std::max(0, trackH - thumbH);
            int thumbTop = trackTop + (panel.maxScroll > 0
                ? MulDiv(availTrack, panel.scrollY, panel.maxScroll)
                : 0);
            FillRectPixels(px, w, h, sbX0, thumbTop, sbX1, thumbTop + thumbH, 92, 154, 224);
        }

        // Top scroll indicator bar: [1, 1, w - 1, 1 + topBarH]
        {
            const int barTop = 1;
            const int barH = panel.topBarH;
            const bool active = panel.CanScrollUp();
            const bool hovered = active && (panel.hoverZone == -1);

            if (hovered) {
                FillVGradientPixels(px, w, h, 1, barTop, w - 1, barTop + barH,
                                    44, 92, 152, 32, 66, 112);
            } else if (active) {
                FillVGradientPixels(px, w, h, 1, barTop, w - 1, barTop + barH,
                                    30, 58, 96, 24, 42, 70);
            } else {
                FillVGradientPixels(px, w, h, 1, barTop, w - 1, barTop + barH,
                                    22, 25, 32, 20, 23, 29);
            }

            // Inner divider line facing items
            if (hovered) {
                FillRectPixels(px, w, h, 1, barTop + barH - 1, w - 1, barTop + barH, 125, 210, 255);
            } else if (active) {
                FillRectPixels(px, w, h, 1, barTop + barH - 1, w - 1, barTop + barH, 78, 172, 255);
            } else {
                FillRectPixels(px, w, h, 1, barTop + barH - 1, w - 1, barTop + barH, 46, 50, 60);
            }

            // Full-width UP arrow graphic
            int ar = hovered ? 215 : (active ? 110 : 54);
            int ag = hovered ? 245 : (active ? 205 : 58);
            int ab = hovered ? 255 : (active ? 255 : 68);
            DrawFullWidthIndicatorArrow(px, w, h, barTop, barH, true, ctx, ar, ag, ab);
        }

        // Bottom scroll indicator bar: [1, h - 1 - botBarH, w - 1, h - 1]
        {
            const int barTop = h - 1 - panel.botBarH;
            const int barH = panel.botBarH;
            const bool active = panel.CanScrollDown();
            const bool hovered = active && (panel.hoverZone == 1);

            if (hovered) {
                FillVGradientPixels(px, w, h, 1, barTop, w - 1, barTop + barH,
                                    32, 66, 112, 44, 92, 152);
            } else if (active) {
                FillVGradientPixels(px, w, h, 1, barTop, w - 1, barTop + barH,
                                    24, 42, 70, 30, 58, 96);
            } else {
                FillVGradientPixels(px, w, h, 1, barTop, w - 1, barTop + barH,
                                    20, 23, 29, 22, 25, 32);
            }

            // Inner divider line facing items
            if (hovered) {
                FillRectPixels(px, w, h, 1, barTop, w - 1, barTop + 1, 125, 210, 255);
            } else if (active) {
                FillRectPixels(px, w, h, 1, barTop, w - 1, barTop + 1, 78, 172, 255);
            } else {
                FillRectPixels(px, w, h, 1, barTop, w - 1, barTop + 1, 46, 50, 60);
            }

            // Full-width DOWN arrow graphic
            int ar = hovered ? 215 : (active ? 110 : 54);
            int ag = hovered ? 245 : (active ? 205 : 58);
            int ab = hovered ? 255 : (active ? 255 : 68);
            DrawFullWidthIndicatorArrow(px, w, h, barTop, barH, false, ctx, ar, ag, ab);
        }
    }

    // 7. 1px outer perimeter border RGB(72, 82, 98)
    FillRectPixels(px, w, h, 0, 0, w, 1, 72, 82, 98);
    FillRectPixels(px, w, h, 0, h - 1, w, h, 72, 82, 98);
    FillRectPixels(px, w, h, 0, 0, 1, h, 72, 82, 98);
    FillRectPixels(px, w, h, w - 1, 0, w, h, 72, 82, 98);

    BitBlt(hdc, 0, 0, w, h, panel.memDC, 0, 0, SRCCOPY);
    ReleaseDC(panel.hwnd, hdc);
}

void ParseHMenu(HMENU hMenu, std::vector<MenuItem>& outItems) {
    outItems.clear();
    if (!hMenu) return;

    int count = GetMenuItemCount(hMenu);
    if (count <= 0) return;

    outItems.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        MENUITEMINFOW mii{};
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_FTYPE | MIIM_STATE | MIIM_ID | MIIM_SUBMENU | MIIM_STRING;
        mii.dwTypeData = nullptr;
        mii.cch = 0;
        if (!GetMenuItemInfoW(hMenu, static_cast<UINT>(i), TRUE, &mii)) continue;

        MenuItem item;
        item.isSeparator = (mii.fType & MFT_SEPARATOR) != 0;
        item.isChecked = (mii.fState & MFS_CHECKED) != 0;
        item.isDisabled = (mii.fState & (MFS_DISABLED | MFS_GRAYED)) != 0;
        item.id = mii.wID;

        if (!item.isSeparator && mii.cch > 0) {
            std::wstring buf(static_cast<size_t>(mii.cch) + 1, L'\0');
            mii.dwTypeData = &buf[0];
            mii.cch = static_cast<UINT>(buf.size());
            if (GetMenuItemInfoW(hMenu, static_cast<UINT>(i), TRUE, &mii)) {
                buf.resize(std::wcslen(buf.c_str()));
                item.text = std::move(buf);
            }
        }

        if (mii.hSubMenu) {
            item.hasSubmenu = true;
            ParseHMenu(mii.hSubMenu, item.submenu);
        }

        outItems.push_back(std::move(item));
    }
}

void CloseChildPanelsFrom(PopupContext& ctx, int panelIdx) {
    while (static_cast<int>(ctx.panels.size()) > panelIdx + 1) {
        MenuPanel* back = ctx.panels.back();
        ctx.panels.pop_back();
        delete back;
    }
    if (panelIdx >= 0 && panelIdx < static_cast<int>(ctx.panels.size())) {
        ctx.panels[panelIdx]->openChildItem = -1;
        ctx.panels[panelIdx]->pendingSubmenuItem = -1;
        if (ctx.panels[panelIdx]->hwnd) {
            KillTimer(ctx.panels[panelIdx]->hwnd, kTimerSubmenuOpen);
            KillTimer(ctx.panels[panelIdx]->hwnd, kTimerSubmenuClose);
        }
    }
}

int FindPanelByHwnd(const PopupContext& ctx, HWND hwnd) {
    for (int i = static_cast<int>(ctx.panels.size()) - 1; i >= 0; --i) {
        if (ctx.panels[i]->hwnd == hwnd) return i;
    }
    return -1;
}

int FindPanelAtScreenPoint(const PopupContext& ctx, POINT screenPt) {
    for (int i = static_cast<int>(ctx.panels.size()) - 1; i >= 0; --i) {
        RECT rc{};
        if (ctx.panels[i]->hwnd && GetWindowRect(ctx.panels[i]->hwnd, &rc)) {
            if (PtInRect(&rc, screenPt)) return i;
        }
    }
    return -1;
}

int HitTestItemInPanel(const MenuPanel& panel, POINT clientPt) {
    if (clientPt.x < 1 || clientPt.x >= panel.width - 1) return -1;
    int contentTop = panel.ContentTop();
    int contentBot = panel.ContentBottom();
    if (clientPt.y < contentTop || clientPt.y >= contentBot) return -1;

    int contentY = clientPt.y - contentTop + panel.scrollY;
    for (int i = 0; i < static_cast<int>(panel.items.size()); ++i) {
        const MenuItem& item = panel.items[i];
        if (contentY >= item.y && contentY < item.y + item.h) {
            return item.isSeparator ? -1 : i;
        }
    }
    return -1;
}

int HitTestZoneInPanel(const MenuPanel& panel, POINT clientPt) {
    if (!panel.scrollable) return 0;
    if (clientPt.x < 1 || clientPt.x >= panel.width - 1) return 0;
    if (clientPt.y >= 1 && clientPt.y < 1 + panel.topBarH) return -1;
    if (clientPt.y >= panel.height - 1 - panel.botBarH && clientPt.y < panel.height - 1) return 1;
    return 0;
}

void UpdatePanelHoverFromCursor(MenuPanel& panel) {
    POINT pt{};
    GetCursorPos(&pt);
    RECT rc{};
    if (!GetWindowRect(panel.hwnd, &rc) || !PtInRect(&rc, pt)) {
        bool changed = (panel.hoveredItem != -1 || panel.hoverZone != 0);
        panel.hoveredItem = -1;
        panel.hoverZone = 0;
        if (panel.autoScrollDir != 0) {
            panel.autoScrollDir = 0;
            KillTimer(panel.hwnd, kTimerAutoScroll);
        }
        if (changed) PaintMenuPanel(panel);
        return;
    }

    POINT cpt = pt;
    ScreenToClient(panel.hwnd, &cpt);
    int zone = HitTestZoneInPanel(panel, cpt);
    int hit = (zone == 0) ? HitTestItemInPanel(panel, cpt) : -1;

    bool changed = (panel.hoverZone != zone || panel.hoveredItem != hit);
    panel.hoverZone = zone;
    panel.hoveredItem = hit;
    if (changed) PaintMenuPanel(panel);
}

void ScrollPanelBy(MenuPanel& panel, int deltaY, int panelIdx) {
    if (!panel.scrollable) return;
    int oldScroll = panel.scrollY;
    panel.scrollY = std::clamp(panel.scrollY + deltaY, 0, panel.maxScroll);
    if (panel.scrollY != oldScroll) {
        if (panel.ctx && panel.openChildItem != -1) {
            CloseChildPanelsFrom(*panel.ctx, panelIdx);
        }
        UpdatePanelHoverFromCursor(panel);
        PaintMenuPanel(panel);
    }
}

void EnsureItemVisible(MenuPanel& panel, int idx) {
    if (!panel.scrollable || idx < 0 || idx >= static_cast<int>(panel.items.size())) return;
    const MenuItem& item = panel.items[idx];
    if (item.y < panel.scrollY) {
        panel.scrollY = item.y;
    } else if (item.y + item.h > panel.scrollY + panel.viewportH) {
        panel.scrollY = item.y + item.h - panel.viewportH;
    }
    panel.ClampScroll();
}

MenuPanel* CreateAndShowPanel(PopupContext& ctx, const std::vector<MenuItem>& items,
                              POINT anchorPt, const RECT* parentItemRect,
                              int parentPanelIdx, int parentItemIdx);

void OpenSubmenuForPanelItem(PopupContext& ctx, int panelIdx, int itemIdx) {
    if (panelIdx < 0 || panelIdx >= static_cast<int>(ctx.panels.size())) return;
    MenuPanel* parent = ctx.panels[panelIdx];
    if (itemIdx < 0 || itemIdx >= static_cast<int>(parent->items.size())) return;
    const MenuItem& item = parent->items[itemIdx];
    if (!item.hasSubmenu || item.isDisabled || item.submenu.empty()) return;

    if (parent->openChildItem == itemIdx && static_cast<int>(ctx.panels.size()) > panelIdx + 1) {
        return;
    }

    CloseChildPanelsFrom(ctx, panelIdx);

    RECT winRc{};
    GetWindowRect(parent->hwnd, &winRc);
    int contentTop = parent->ContentTop();
    int iy0 = winRc.top + contentTop + item.y - parent->scrollY;
    int iy1 = iy0 + item.h;
    RECT itemScreenRc{ winRc.left, iy0, winRc.right, iy1 };

    POINT anchor{ winRc.right - ctx.Scale(2), iy0 };
    MenuPanel* child = CreateAndShowPanel(ctx, item.submenu, anchor, &itemScreenRc, panelIdx, itemIdx);
    if (child) {
        parent->openChildItem = itemIdx;
        PaintMenuPanel(*parent);
    }
}

LRESULT CALLBACK MenuWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MenuPanel* panel = reinterpret_cast<MenuPanel*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_NCCREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return TRUE;
        }

        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);
            if (panel) PaintMenuPanel(*panel);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!panel || !panel->ctx) break;
            PopupContext& ctx = *panel->ctx;
            int panelIdx = FindPanelByHwnd(ctx, hwnd);
            if (panelIdx < 0) break;

            TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);

            POINT cpt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            int zone = HitTestZoneInPanel(*panel, cpt);
            int hit = (zone == 0) ? HitTestItemInPanel(*panel, cpt) : -1;

            bool needRepaint = (panel->hoverZone != zone || panel->hoveredItem != hit);
            panel->hoverZone = zone;
            panel->hoveredItem = hit;

            // Indicator auto-scroll timer
            int desiredDir = 0;
            if (zone == -1 && panel->CanScrollUp()) desiredDir = -1;
            else if (zone == 1 && panel->CanScrollDown()) desiredDir = 1;

            if (desiredDir != panel->autoScrollDir) {
                panel->autoScrollDir = desiredDir;
                if (desiredDir != 0) {
                    SetTimer(hwnd, kTimerAutoScroll, 30, nullptr);
                } else {
                    KillTimer(hwnd, kTimerAutoScroll);
                }
            }

            // Submenu hover timers
            if (hit >= 0 && !panel->items[hit].isDisabled && panel->items[hit].hasSubmenu) {
                KillTimer(hwnd, kTimerSubmenuClose);
                if (panel->openChildItem != hit) {
                    if (panel->openChildItem != -1) {
                        // Switch sibling submenu immediately
                        OpenSubmenuForPanelItem(ctx, panelIdx, hit);
                    } else if (panel->pendingSubmenuItem != hit) {
                        panel->pendingSubmenuItem = hit;
                        SetTimer(hwnd, kTimerSubmenuOpen, 150, nullptr);
                    }
                }
            } else {
                KillTimer(hwnd, kTimerSubmenuOpen);
                panel->pendingSubmenuItem = -1;
                if (panel->openChildItem != -1 && (zone != 0 || hit != panel->openChildItem)) {
                    SetTimer(hwnd, kTimerSubmenuClose, 200, nullptr);
                }
            }

            if (needRepaint) PaintMenuPanel(*panel);
            return 0;
        }

        case WM_MOUSELEAVE: {
            if (!panel || !panel->ctx) break;
            if (panel->autoScrollDir != 0) {
                panel->autoScrollDir = 0;
                KillTimer(hwnd, kTimerAutoScroll);
            }
            KillTimer(hwnd, kTimerSubmenuOpen);
            panel->pendingSubmenuItem = -1;
            bool changed = (panel->hoverZone != 0 ||
                            (panel->hoveredItem != -1 && panel->hoveredItem != panel->openChildItem));
            panel->hoverZone = 0;
            if (panel->openChildItem == -1) {
                panel->hoveredItem = -1;
            } else {
                panel->hoveredItem = panel->openChildItem;
            }
            if (changed) PaintMenuPanel(*panel);
            return 0;
        }

        case WM_TIMER: {
            if (!panel || !panel->ctx) break;
            PopupContext& ctx = *panel->ctx;
            int panelIdx = FindPanelByHwnd(ctx, hwnd);
            if (panelIdx < 0) break;

            if (wParam == kTimerAutoScroll) {
                if (panel->autoScrollDir != 0) {
                    int step = std::max(1, ctx.Scale(8));
                    ScrollPanelBy(*panel, panel->autoScrollDir * step, panelIdx);
                    if ((panel->autoScrollDir < 0 && !panel->CanScrollUp()) ||
                        (panel->autoScrollDir > 0 && !panel->CanScrollDown())) {
                        panel->autoScrollDir = 0;
                        KillTimer(hwnd, kTimerAutoScroll);
                    }
                }
            } else if (wParam == kTimerSubmenuOpen) {
                KillTimer(hwnd, kTimerSubmenuOpen);
                int target = panel->pendingSubmenuItem;
                panel->pendingSubmenuItem = -1;
                if (target >= 0 && target == panel->hoveredItem) {
                    OpenSubmenuForPanelItem(ctx, panelIdx, target);
                }
            } else if (wParam == kTimerSubmenuClose) {
                KillTimer(hwnd, kTimerSubmenuClose);
                POINT pt{};
                GetCursorPos(&pt);
                int cursorPanel = FindPanelAtScreenPoint(ctx, pt);
                if (cursorPanel <= panelIdx) {
                    if (panel->hoveredItem != panel->openChildItem) {
                        CloseChildPanelsFrom(ctx, panelIdx);
                        PaintMenuPanel(*panel);
                    }
                }
            }
            return 0;
        }

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN: {
            if (!panel || !panel->ctx) break;
            PopupContext& ctx = *panel->ctx;
            if (msg == WM_LBUTTONDOWN) ctx.lmbPressedInside = true;
            else ctx.rmbPressedInside = true;

            int panelIdx = FindPanelByHwnd(ctx, hwnd);
            if (panelIdx < 0) break;

            POINT cpt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            int zone = HitTestZoneInPanel(*panel, cpt);
            if (zone != 0) {
                ScrollPanelBy(*panel, zone * panel->itemH * 3, panelIdx);
                return 0;
            }

            int hit = HitTestItemInPanel(*panel, cpt);
            if (hit >= 0 && !panel->items[hit].isDisabled && panel->items[hit].hasSubmenu) {
                OpenSubmenuForPanelItem(ctx, panelIdx, hit);
            }
            return 0;
        }

        case WM_LBUTTONUP:
        case WM_RBUTTONUP: {
            if (!panel || !panel->ctx) break;
            PopupContext& ctx = *panel->ctx;
            bool wasDown = (msg == WM_LBUTTONUP) ? ctx.lmbPressedInside : ctx.rmbPressedInside;
            if (msg == WM_LBUTTONUP) ctx.lmbPressedInside = false;
            else ctx.rmbPressedInside = false;
            if (!wasDown) return 0;

            int panelIdx = FindPanelByHwnd(ctx, hwnd);
            if (panelIdx < 0) break;

            POINT cpt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            int zone = HitTestZoneInPanel(*panel, cpt);
            if (zone != 0) return 0;

            int hit = HitTestItemInPanel(*panel, cpt);
            if (hit >= 0) {
                const MenuItem& item = panel->items[hit];
                if (!item.isDisabled && !item.isSeparator && !item.hasSubmenu) {
                    ctx.resultCmd = static_cast<int>(item.id);
                    ctx.done = true;
                }
            }
            return 0;
        }
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool EnsureMenuClassRegistered(HINSTANCE hInst) {
    WNDCLASSEXW existing{};
    if (GetClassInfoExW(hInst, kMenuClassName, &existing)) return true;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DROPSHADOW | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MenuWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kMenuClassName;
    return RegisterClassExW(&wc) != 0;
}

MenuPanel* CreateAndShowPanel(PopupContext& ctx, const std::vector<MenuItem>& items,
                              POINT anchorPt, const RECT* parentItemRect,
                              int parentPanelIdx, int parentItemIdx) {
    if (items.empty()) return nullptr;

    HMONITOR mon = MonitorFromPoint(anchorPt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{ sizeof(mi) };
    if (!GetMonitorInfoW(mon, &mi)) {
        mi.rcWork = { 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN) };
    }
    const RECT work = mi.rcWork;
    const int margin = ctx.Scale(8);

    auto* panel = new MenuPanel();
    panel->ctx = &ctx;
    panel->items = items;
    panel->parentPanelIdx = parentPanelIdx;
    panel->parentItemIdx = parentItemIdx;
    panel->itemH = ctx.Scale(28);
    panel->sepH = ctx.Scale(9);
    panel->padY = ctx.Scale(4);
    panel->checkColW = ctx.Scale(28);
    panel->subArrowColW = ctx.Scale(24);
    panel->scrollbarW = ctx.Scale(6);

    // Measure text width using screen DC
    HDC screenDC = GetDC(nullptr);
    HFONT oldFont = static_cast<HFONT>(SelectObject(screenDC, ctx.font));

    int maxTextW = ctx.Scale(140);
    int curY = panel->padY;
    for (MenuItem& item : panel->items) {
        item.y = curY;
        if (item.isSeparator) {
            item.h = panel->sepH;
        } else {
            item.h = panel->itemH;
            SIZE sz{};
            if (!item.text.empty() && GetTextExtentPoint32W(screenDC, item.text.c_str(),
                                                            static_cast<int>(item.text.size()), &sz)) {
                maxTextW = std::max(maxTextW, static_cast<int>(sz.cx));
            }
        }
        curY += item.h;
    }
    panel->totalContentH = curY + panel->padY;

    SelectObject(screenDC, oldFont);
    ReleaseDC(nullptr, screenDC);

    int maxMenuW = std::max(ctx.Scale(220), static_cast<int>((work.right - work.left) - margin * 2));
    int desiredW = panel->checkColW + ctx.Scale(2) + maxTextW + ctx.Scale(12) +
                   panel->subArrowColW + ctx.Scale(14);
    panel->width = std::clamp(desiredW, ctx.Scale(200), maxMenuW);

    int maxMenuH = std::max(ctx.Scale(160), static_cast<int>((work.bottom - work.top) - margin * 2));
    if (panel->totalContentH + 2 > maxMenuH) {
        panel->scrollable = true;
        panel->topBarH = ctx.Scale(26);
        panel->botBarH = ctx.Scale(26);
        panel->height = maxMenuH;
        panel->viewportH = std::max(1, panel->height - 2 - panel->topBarH - panel->botBarH);
        panel->maxScroll = std::max(0, panel->totalContentH - panel->viewportH);
    } else {
        panel->scrollable = false;
        panel->topBarH = 0;
        panel->botBarH = 0;
        panel->height = panel->totalContentH + 2;
        panel->viewportH = panel->totalContentH;
        panel->maxScroll = 0;
    }

    // Compute screen position
    int x = anchorPt.x;
    int y = anchorPt.y;
    if (parentItemRect) {
        // Submenu: try right side of parent, flip left if overflowing right edge
        x = parentItemRect->right - ctx.Scale(2);
        if (x + panel->width > work.right - margin) {
            int altX = parentItemRect->left - panel->width + ctx.Scale(2);
            if (altX >= work.left + margin) {
                x = altX;
            } else {
                x = work.right - margin - panel->width;
            }
        }
        y = parentItemRect->top;
        if (y + panel->height > work.bottom - margin) {
            y = work.bottom - margin - panel->height;
        }
        if (y < work.top + margin) y = work.top + margin;
        if (x < work.left + margin) x = work.left + margin;
    } else {
        // Root menu: flip left/up if overflowing work area
        if (x + panel->width > work.right - margin) {
            x = std::max(static_cast<int>(work.left) + margin, static_cast<int>(anchorPt.x) - panel->width);
        }
        if (y + panel->height > work.bottom - margin) {
            int flippedY = anchorPt.y - panel->height;
            if (flippedY >= work.top + margin) {
                y = flippedY;
            } else {
                y = work.bottom - margin - panel->height;
            }
        }
        if (x < work.left + margin) x = work.left + margin;
        if (y < work.top + margin) y = work.top + margin;
    }

    HINSTANCE hInst = GetModuleHandleW(nullptr);
    panel->hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        kMenuClassName,
        L"",
        WS_POPUP | WS_CLIPCHILDREN,
        x, y, panel->width, panel->height,
        ctx.ownerHwnd,
        nullptr,
        hInst,
        panel);

    if (!panel->hwnd) {
        delete panel;
        return nullptr;
    }

    // Win11 rounded corners (DWMWA_WINDOW_CORNER_PREFERENCE = 33, DWMWCP_ROUND = 2)
    DWORD cornerPref = 2;
    DwmSetWindowAttribute(panel->hwnd, 33, &cornerPref, sizeof(cornerPref));

    ctx.panels.push_back(panel);
    ShowWindow(panel->hwnd, SW_SHOWNA);
    PaintMenuPanel(*panel);
    return panel;
}

int FindNextSelectableItem(const MenuPanel& panel, int startIdx, int dir) {
    const int n = static_cast<int>(panel.items.size());
    if (n <= 0) return -1;
    int idx = startIdx;
    for (int step = 0; step < n; ++step) {
        idx = (idx + dir + n) % n;
        const MenuItem& item = panel.items[idx];
        if (!item.isSeparator && !item.isDisabled) return idx;
    }
    return -1;
}

void HandleKeyDown(PopupContext& ctx, WPARAM vk) {
    if (ctx.panels.empty()) return;
    int panelIdx = static_cast<int>(ctx.panels.size()) - 1;
    MenuPanel* panel = ctx.panels[panelIdx];

    if (vk == VK_ESCAPE) {
        ctx.resultCmd = 0;
        ctx.done = true;
        return;
    }
    if (vk == VK_LEFT) {
        if (panelIdx > 0) {
            int parentItem = panel->parentItemIdx;
            CloseChildPanelsFrom(ctx, panelIdx - 1);
            MenuPanel* parent = ctx.panels[panelIdx - 1];
            parent->hoveredItem = parentItem;
            PaintMenuPanel(*parent);
        }
        return;
    }
    if (vk == VK_RIGHT) {
        int cur = panel->hoveredItem;
        if (cur >= 0 && cur < static_cast<int>(panel->items.size()) &&
            panel->items[cur].hasSubmenu && !panel->items[cur].isDisabled) {
            OpenSubmenuForPanelItem(ctx, panelIdx, cur);
            if (static_cast<int>(ctx.panels.size()) > panelIdx + 1) {
                MenuPanel* child = ctx.panels[panelIdx + 1];
                int first = FindNextSelectableItem(*child, -1, 1);
                if (first >= 0) {
                    child->hoveredItem = first;
                    EnsureItemVisible(*child, first);
                    PaintMenuPanel(*child);
                }
            }
        }
        return;
    }
    if (vk == VK_RETURN) {
        int cur = panel->hoveredItem;
        if (cur >= 0 && cur < static_cast<int>(panel->items.size())) {
            const MenuItem& item = panel->items[cur];
            if (!item.isDisabled && !item.isSeparator) {
                if (item.hasSubmenu) {
                    OpenSubmenuForPanelItem(ctx, panelIdx, cur);
                } else {
                    ctx.resultCmd = static_cast<int>(item.id);
                    ctx.done = true;
                }
            }
        }
        return;
    }
    if (vk == VK_DOWN || vk == VK_UP || vk == VK_HOME || vk == VK_END ||
        vk == VK_NEXT || vk == VK_PRIOR) {
        const int n = static_cast<int>(panel->items.size());
        if (n <= 0) return;
        int next = -1;
        if (vk == VK_DOWN) {
            int start = (panel->hoveredItem >= 0) ? panel->hoveredItem : -1;
            next = FindNextSelectableItem(*panel, start, 1);
        } else if (vk == VK_UP) {
            int start = (panel->hoveredItem >= 0) ? panel->hoveredItem : 0;
            next = FindNextSelectableItem(*panel, start, -1);
        } else if (vk == VK_HOME) {
            next = FindNextSelectableItem(*panel, -1, 1);
        } else if (vk == VK_END) {
            next = FindNextSelectableItem(*panel, 0, -1);
        } else if (vk == VK_NEXT || vk == VK_PRIOR) {
            int jump = std::max(1, panel->viewportH / std::max(1, panel->itemH) - 1);
            int cur = (panel->hoveredItem >= 0) ? panel->hoveredItem : 0;
            int dir = (vk == VK_NEXT) ? 1 : -1;
            int target = std::clamp(cur + dir * jump, 0, n - 1);
            next = FindNextSelectableItem(*panel, target - dir, dir);
        }
        if (next >= 0) {
            panel->hoveredItem = next;
            EnsureItemVisible(*panel, next);
            PaintMenuPanel(*panel);
        }
    }
}

UINT QueryWindowDpi(HWND hwnd) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32 && hwnd) {
        using GetDpiForWindowFn = UINT(WINAPI*)(HWND);
        auto fn = reinterpret_cast<GetDpiForWindowFn>(GetProcAddress(user32, "GetDpiForWindow"));
        if (fn) {
            UINT d = fn(hwnd);
            if (d > 0) return d;
        }
    }
    HDC hdc = GetDC(hwnd);
    UINT dpi = 96;
    if (hdc) {
        int px = GetDeviceCaps(hdc, LOGPIXELSX);
        if (px > 0) dpi = static_cast<UINT>(px);
        ReleaseDC(hwnd, hdc);
    }
    return dpi;
}

} // namespace

int TrackScrollablePopupMenu(HMENU hMenu, POINT screenPt, HWND ownerHwnd) {
    if (!hMenu || !ownerHwnd) return 0;

    std::vector<MenuItem> rootItems;
    ParseHMenu(hMenu, rootItems);
    if (rootItems.empty()) return 0;

    if (!EnsureMenuClassRegistered(GetModuleHandleW(nullptr))) return 0;

    PopupContext ctx;
    ctx.ownerHwnd = ownerHwnd;
    ctx.dpi = QueryWindowDpi(ownerHwnd);
    ctx.font = CreateFontW(
        -ctx.Scale(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        L"Microsoft JhengHei UI");

    if (!ctx.font) return 0;

    if (!CreateAndShowPanel(ctx, rootItems, screenPt, nullptr, -1, -1)) {
        DeleteObject(ctx.font);
        return 0;
    }

    MSG msg{};
    while (!ctx.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_QUIT) {
            PostQuitMessage(static_cast<int>(msg.wParam));
            ctx.resultCmd = 0;
            ctx.done = true;
            break;
        }

        // Intercept mouse wheel everywhere while popup is open so it scrolls the hovered panel
        // and never leaks zoom events to the 3D background window.
        if (msg.message == WM_MOUSEWHEEL) {
            POINT pt{ GET_X_LPARAM(msg.lParam), GET_Y_LPARAM(msg.lParam) };
            int targetIdx = FindPanelAtScreenPoint(ctx, pt);
            if (targetIdx >= 0) {
                MenuPanel* target = ctx.panels[targetIdx];
                if (target->scrollable) {
                    int delta = GET_WHEEL_DELTA_WPARAM(msg.wParam);
                    target->wheelAccum += delta;
                    int scrollUnit = target->itemH * 3;
                    int pxDelta = (target->wheelAccum * scrollUnit) / WHEEL_DELTA;
                    if (pxDelta != 0) {
                        target->wheelAccum -= (pxDelta * WHEEL_DELTA) / scrollUnit;
                        ScrollPanelBy(*target, -pxDelta, targetIdx);
                    }
                }
            }
            continue;
        }

        if (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) {
            HandleKeyDown(ctx, msg.wParam);
            continue;
        }

        bool isMenuHwnd = (FindPanelByHwnd(ctx, msg.hwnd) >= 0);

        if (!isMenuHwnd) {
            if (msg.message == WM_LBUTTONDOWN || msg.message == WM_RBUTTONDOWN ||
                msg.message == WM_MBUTTONDOWN || msg.message == WM_NCLBUTTONDOWN ||
                msg.message == WM_NCRBUTTONDOWN) {
                ctx.resultCmd = 0;
                ctx.done = true;
                continue; // Consume outside click so it cleanly dismisses without triggering owner actions
            }
            if ((msg.message == WM_ACTIVATE && LOWORD(msg.wParam) == WA_INACTIVE) ||
                (msg.message == WM_ACTIVATEAPP && msg.wParam == FALSE) ||
                msg.message == WM_CANCELMODE ||
                msg.message == WM_KILLFOCUS) {
                ctx.resultCmd = 0;
                ctx.done = true;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
                continue;
            }
            if (msg.hwnd == ownerHwnd && (msg.message == WM_CLOSE || msg.message == WM_DESTROY)) {
                ctx.resultCmd = 0;
                ctx.done = true;
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
                continue;
            }
        }

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CloseChildPanelsFrom(ctx, -1);
    if (ctx.font) {
        DeleteObject(ctx.font);
        ctx.font = nullptr;
    }
    return ctx.resultCmd;
}
