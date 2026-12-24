#include "primitives.hpp"

#include <algorithm>
#include <cstdlib>

#ifdef __3DS__
#include <citro2d.h>
#endif

namespace medsim3ds {
namespace ui {

namespace { int g_stereo_dx = 0; }
void set_stereo_offset(int dx) noexcept { g_stereo_dx = dx; }

void fill_rect(int x, int y, int w, int h, Color c) {
#ifdef __3DS__
    if (w <= 0 || h <= 0) return;
    C2D_DrawRectSolid(static_cast<float>(x + g_stereo_dx), static_cast<float>(y), 0.5f,
                      static_cast<float>(w), static_cast<float>(h), c.abgr);
#else
    (void)x; (void)y; (void)w; (void)h; (void)c;
#endif
}

void outline_rect(int x, int y, int w, int h, Color border, Color fill) {
    if (w <= 0 || h <= 0) return;
    fill_rect(x, y, w, h, border);
    if (w > 2 && h > 2) fill_rect(x + 1, y + 1, w - 2, h - 2, fill);
}

void draw_card(int x, int y, int w, int h, Color border, Color fill, Color outer_bg) {
    if (w <= 4 || h <= 4) { outline_rect(x, y, w, h, border, fill); return; }
    outline_rect(x, y, w, h, border, fill);
    fill_rect(x,         y,         1, 1, outer_bg);
    fill_rect(x + w - 1, y,         1, 1, outer_bg);
    fill_rect(x,         y + h - 1, 1, 1, outer_bg);
    fill_rect(x + w - 1, y + h - 1, 1, 1, outer_bg);
    fill_rect(x + 1,     y + 1,     1, 1, border);
    fill_rect(x + w - 2, y + 1,     1, 1, border);
    fill_rect(x + 1,     y + h - 2, 1, 1, border);
    fill_rect(x + w - 2, y + h - 2, 1, 1, border);
}

void hline(int x, int y, int w, Color c) { fill_rect(x, y, w, 1, c); }
void vline(int x, int y, int h, Color c) { fill_rect(x, y, 1, h, c); }

void fill_circle(int cx, int cy, int r, Color c) {
#ifdef __3DS__
    if (r <= 0) return;
    C2D_DrawCircleSolid(static_cast<float>(cx + g_stereo_dx), static_cast<float>(cy), 0.5f,
                        static_cast<float>(r), c.abgr);
#else
    (void)cx; (void)cy; (void)r; (void)c;
#endif
}

void draw_line(int x0, int y0, int x1, int y1, int thickness, Color c) {
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    int th = std::max(1, thickness);
    int half = th / 2;

    for (;;) {
        fill_rect(x0 - half, y0 - half, th, th, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

void draw_ecg_grid(int x, int y, int w, int h, int minor_px, const ThemeTokens& t, GridMode mode) {
    fill_rect(x, y, w, h, t.ecg_bg);
    if (mode == GridMode::Plain) return;

    if (minor_px < 2) minor_px = 4;
    int major_px = minor_px * 5;

    if (mode == GridMode::Full1mm5mm) {
        for (int gx = x + minor_px; gx < x + w; gx += minor_px) {
            if (((gx - x) % major_px) != 0) vline(gx, y, h, t.ecg_grid_minor);
        }
        for (int gy = y + minor_px; gy < y + h; gy += minor_px) {
            if (((gy - y) % major_px) != 0) hline(x, gy, w, t.ecg_grid_minor);
        }
    }
    for (int gx = x; gx < x + w; gx += major_px) vline(gx, y, h, t.ecg_grid_major);
    for (int gy = y; gy < y + h; gy += major_px) hline(x, gy, w, t.ecg_grid_major);
}

void draw_calibration_pulse(int x, int baseline_y, int mm_px, int gain_idx, Color c) {
    int mult = (gain_idx == 0) ? 5 : ((gain_idx == 2) ? 15 : 10);
    int ph = mult * mm_px;
    int pw = std::max(8, 3 * mm_px);
    hline(x, baseline_y, 3, c);
    vline(x + 3, baseline_y - ph, ph + 1, c);
    hline(x + 3, baseline_y - ph, pw, c);
    vline(x + 3 + pw, baseline_y - ph, ph + 1, c);
    hline(x + 3 + pw, baseline_y, 3, c);
}

void draw_trace_step(int x, int y_prev, int y_cur, int min_y, int max_y, int thickness, Color c) {
    int y0 = std::clamp(std::min(y_prev, y_cur), min_y, max_y);
    int y1 = std::clamp(std::max(y_prev, y_cur), min_y, max_y);
    int h  = (y1 - y0) + std::max(1, thickness);
    if (y0 + h > max_y + 1) h = std::max(1, max_y + 1 - y0);
    fill_rect(x, y0, std::max(1, thickness), h, c);
}

void draw_battery(int x, int y, uint8_t level_0_to_5, bool charging, const ThemeTokens& t) {
    outline_rect(x, y, 16, 8, t.text_muted, t.bg);
    fill_rect(x + 16, y + 2, 2, 4, t.text_muted);
    uint8_t lvl = level_0_to_5 > 5 ? 5 : level_0_to_5;
    int fw = (12 * static_cast<int>(lvl)) / 5;
    Color clr = charging ? t.ok : (lvl <= 1 ? t.danger : t.text_secondary);
    if (fw > 0) fill_rect(x + 2, y + 2, fw, 4, clr);
}

void draw_heart(int x, int y, Color c) {
    fill_rect(x + 1, y + 0, 3, 2, c);
    fill_rect(x + 5, y + 0, 3, 2, c);
    fill_rect(x + 0, y + 1, 9, 3, c);
    fill_rect(x + 1, y + 4, 7, 2, c);
    fill_rect(x + 3, y + 6, 3, 1, c);
    fill_rect(x + 4, y + 7, 1, 1, c);
}

void draw_star(int x, int y, bool filled, Color c, Color bg) {
    fill_rect(x + 4, y + 0, 1, 9, c);
    fill_rect(x + 0, y + 3, 9, 2, c);
    fill_rect(x + 2, y + 2, 5, 4, c);
    fill_rect(x + 1, y + 6, 3, 2, c);
    fill_rect(x + 5, y + 6, 3, 2, c);
    if (!filled) fill_rect(x + 3, y + 3, 3, 2, bg);
}

} // namespace ui
} // namespace medsim3ds
