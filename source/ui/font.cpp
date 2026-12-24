#include "font.hpp"
#include "font_data.hpp"

#include <cmath>
#include <cstring>

#ifdef __3DS__
#include <3ds.h>
#include <citro2d.h>
extern "C" {
#include "font_atlas_t3x.h"
}
#endif

namespace medsim3ds {
namespace font {

namespace {

#ifdef __3DS__
C2D_SpriteSheet g_sheet = nullptr;
C2D_Image       g_atlas{};
bool            g_loaded = false;
#endif
int g_font_stereo_dx = 0;

const GlyphMetric& lookup(uint32_t cp, bool bold) noexcept {
    const GlyphMetric* tbl = bold ? kFontBold : kFontRegular;
    int lo = 0, hi = kFontGlyphCnt - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (tbl[mid].cp == cp) return tbl[mid];
        if (tbl[mid].cp < cp) lo = mid + 1;
        else hi = mid - 1;
    }
    return tbl[0]; // Space fallback
}

void draw_glyph(uint32_t cp, float x, float y, float scale, bool bold, Color color) {
#ifdef __3DS__
    if (!g_loaded) return;
    const GlyphMetric& g = lookup(cp, bold);
    if (g.w == 0 || g.h == 0) return;

    const Tex3DS_SubTexture* base = g_atlas.subtex;
    float u_span = base->right - base->left;
    float v_span = base->bottom - base->top;

    Tex3DS_SubTexture sub{};
    sub.width  = g.w;
    sub.height = g.h;
    sub.left   = base->left + u_span * (static_cast<float>(g.x) / static_cast<float>(kFontAtlasW));
    sub.right  = base->left + u_span * (static_cast<float>(g.x + g.w) / static_cast<float>(kFontAtlasW));
    sub.top    = base->top  + v_span * (static_cast<float>(g.y) / static_cast<float>(kFontAtlasH));
    sub.bottom = base->top  + v_span * (static_cast<float>(g.y + g.h) / static_cast<float>(kFontAtlasH));

    C2D_Image img{g_atlas.tex, &sub};
    C2D_ImageTint tint{};
    C2D_PlainImageTint(&tint, color.abgr, 1.0f);

    float gx = std::floor(x + static_cast<float>(g_font_stereo_dx) + static_cast<float>(g.xoff) * scale + 0.5f);
    float gy = std::floor(y + static_cast<float>(g.yoff) * scale + 0.5f);
    C2D_DrawImageAt(img, gx, gy, 0.5f, &tint, scale, scale);
#else
    (void)cp; (void)x; (void)y; (void)scale; (void)bold; (void)color;
#endif
}

} // namespace

uint32_t utf8_next(const char*& p) noexcept {
    const auto* s = reinterpret_cast<const unsigned char*>(p);
    if (!s || !*s) return 0;
    unsigned char c = *s;
    if (c < 0x80) { p += 1; return c; }
    if ((c & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) {
        p += 2;
        return (static_cast<uint32_t>(c & 0x1F) << 6) | static_cast<uint32_t>(s[1] & 0x3F);
    }
    if ((c & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        p += 3;
        return (static_cast<uint32_t>(c & 0x0F) << 12) |
               (static_cast<uint32_t>(s[1] & 0x3F) << 6) |
               static_cast<uint32_t>(s[2] & 0x3F);
    }
    if ((c & 0xF8) == 0xF0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        p += 4;
        return 0x20u; // Skip astral emoji cleanly
    }
    p += 1;
    return '?';
}

void set_stereo_offset(int dx) noexcept { g_font_stereo_dx = dx; }

bool init() {
#ifdef __3DS__
    g_sheet = C2D_SpriteSheetLoadFromMem(font_atlas_t3x, font_atlas_t3x_size);
    if (g_sheet && C2D_SpriteSheetCount(g_sheet) > 0) {
        g_atlas = C2D_SpriteSheetGetImage(g_sheet, 0);
        C3D_TexSetFilter(g_atlas.tex, GPU_LINEAR, GPU_LINEAR);
        g_loaded = true;
        return true;
    }
    g_loaded = false;
    return false;
#else
    return true;
#endif
}

void exit() {
#ifdef __3DS__
    if (g_sheet) {
        C2D_SpriteSheetFree(g_sheet);
        g_sheet = nullptr;
    }
    g_loaded = false;
#endif
}

float measure_width(const char* text, float scale, bool bold) noexcept {
    if (!text) return 0.0f;
    float w = 0.0f;
    const char* p = text;
    while (*p) {
        uint32_t cp = utf8_next(p);
        if (cp == '\n' || cp == '\r') break;
        w += static_cast<float>(lookup(cp, bold).adv) * scale;
    }
    return w;
}

void draw_line(
    const char* text,
    float x, float y,
    float scale,
    bool bold,
    Color color,
    Align align,
    float max_width
) {
    if (!text || text[0] == '\0') return;
    float full_w = measure_width(text, scale, bold);
    bool trunc = (max_width > 0.0f && full_w > max_width);
    float ell_w = trunc ? measure_width("…", scale, bold) : 0.0f;
    float draw_w = trunc ? max_width : full_w;

    float pen_x = x;
    if (align == Align::Center) pen_x = x - draw_w * 0.5f;
    else if (align == Align::Right) pen_x = x - draw_w;
    pen_x = std::floor(pen_x);
    float start_x = pen_x;
    float draw_y  = std::floor(y);

    const char* p = text;
    while (*p) {
        uint32_t cp = utf8_next(p);
        if (cp == '\n' || cp == '\r') break;
        float adv = static_cast<float>(lookup(cp, bold).adv) * scale;
        if (trunc && (pen_x - start_x) + adv + ell_w > max_width) {
            draw_glyph(0x2026u, pen_x, draw_y, scale, bold, color);
            break;
        }
        draw_glyph(cp, pen_x, draw_y, scale, bold, color);
        pen_x += adv;
    }
}

float draw_wrapped(
    const char* text,
    float x, float y,
    float max_width,
    float clip_top, float clip_bot,
    float scale,
    bool bold,
    Color color
) {
    if (!text || text[0] == '\0') return 0.0f;
    float line_h = std::floor(static_cast<float>(kFontLineH) * scale * 1.15f);
    float pen_x = 0.0f;
    float pen_y = 0.0f;
    const char* p = text;

    while (*p) {
        if (*p == '\r') { ++p; continue; }
        if (*p == '\n') { pen_x = 0.0f; pen_y += line_h; ++p; continue; }
        if (*p == ' ' || *p == '\t') {
            float sw = static_cast<float>(lookup(' ', bold).adv) * scale;
            if (pen_x > 0.0f && pen_x + sw <= max_width) pen_x += sw;
            ++p;
            continue;
        }
        const char* w_start = p;
        float w_width = 0.0f;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') {
            uint32_t cp = utf8_next(p);
            w_width += static_cast<float>(lookup(cp, bold).adv) * scale;
        }
        const char* w_end = p;
        if (pen_x > 0.0f && pen_x + w_width > max_width) {
            pen_x = 0.0f;
            pen_y += line_h;
        }
        float draw_y = std::floor(y + pen_y);
        bool vis = (draw_y + line_h >= clip_top) && (draw_y <= clip_bot);
        const char* q = w_start;
        while (q < w_end) {
            uint32_t cp = utf8_next(q);
            float adv = static_cast<float>(lookup(cp, bold).adv) * scale;
            if (pen_x > 0.0f && pen_x + adv > max_width) {
                pen_x = 0.0f;
                pen_y += line_h;
                draw_y = std::floor(y + pen_y);
                vis = (draw_y + line_h >= clip_top) && (draw_y <= clip_bot);
            }
            if (vis) draw_glyph(cp, x + pen_x, draw_y, scale, bold, color);
            pen_x += adv;
        }
    }
    return pen_y + line_h;
}

} // namespace font
} // namespace medsim3ds
