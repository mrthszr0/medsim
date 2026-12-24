#pragma once

#include "theme.hpp"

#include <cstdint>
#include <string>

namespace medsim3ds {
namespace font {

enum class Align : uint8_t { Left = 0, Center = 1, Right = 2 };

bool  init();
void  set_stereo_offset(int dx) noexcept;
void  exit();

uint32_t utf8_next(const char*& p) noexcept;
float measure_width(const char* text, float scale, bool bold) noexcept;

// Draw crisp integer-snapped single-line UTF-8 text (truncates with ellipsis if max_width > 0)
void draw_line(
    const char* text,
    float x, float y,
    float scale,
    bool bold,
    Color color,
    Align align = Align::Left,
    float max_width = 0.0f
);

// Draw word-wrapped UTF-8 paragraph inside [clip_top, clip_bot], returning total pixel height
float draw_wrapped(
    const char* text,
    float x, float y,
    float max_width,
    float clip_top, float clip_bot,
    float scale,
    bool bold,
    Color color
);

} // namespace font
} // namespace medsim3ds
