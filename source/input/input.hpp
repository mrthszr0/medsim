#pragma once

#include <cstdint>
#include <string>

namespace medsim3ds {

struct InputState {
    uint32_t down   = 0;
    uint32_t held   = 0;
    uint32_t up     = 0;
    uint32_t repeat = 0;

    bool     touch_down = false;
    bool     touch_held = false;
    bool     touch_up   = false;
    int      touch_x    = 0;
    int      touch_y    = 0;
    int      last_tx    = 0;
    int      last_ty    = 0;

    float    cpad_dx       = 0.0f;
    float    cpad_dy       = 0.0f;
    float    cpad_scroll_y = 0.0f;
};

namespace input {

void init(InputState& in);
void poll(InputState& in);
bool swkbd_prompt(const char* hint, const std::string& initial, std::string& out, int max_chars = 160);

} // namespace input
} // namespace medsim3ds
