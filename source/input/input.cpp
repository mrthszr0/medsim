#include "input.hpp"

#include <cstdlib>
#include <cstring>

#ifdef __3DS__
#include <3ds.h>
#include <citro2d.h>
#endif

namespace medsim3ds {
namespace input {

namespace {
constexpr uint32_t kRepeatDelay    = 18;
constexpr uint32_t kRepeatInterval = 4;
uint32_t g_rep_frames[4] = {0, 0, 0, 0};
} // namespace

void init(InputState& in) {
    in = InputState{};
    std::memset(g_rep_frames, 0, sizeof(g_rep_frames));
}

void poll(InputState& in) {
#ifdef __3DS__
    hidScanInput();
    in.down = hidKeysDown();
    in.held = hidKeysHeld();
    in.up   = hidKeysUp();

    touchPosition tp{};
    hidTouchRead(&tp);
    in.touch_down = (in.down & KEY_TOUCH) != 0;
    in.touch_held = (in.held & KEY_TOUCH) != 0;
    in.touch_up   = (in.up   & KEY_TOUCH) != 0;
    if (in.touch_down || in.touch_held) {
        in.touch_x = tp.px;
        in.touch_y = tp.py;
        in.last_tx = tp.px;
        in.last_ty = tp.py;
    }

    circlePosition cp{};
    hidCircleRead(&cp);
    constexpr int kDeadzone = 22;
    if (std::abs(cp.dx) > kDeadzone) {
        in.cpad_dx = static_cast<float>(cp.dx > 0 ? (cp.dx - kDeadzone) : (cp.dx + kDeadzone)) /
                     static_cast<float>(156 - kDeadzone);
    } else {
        in.cpad_dx = 0.0f;
    }
    if (std::abs(cp.dy) > kDeadzone) {
        in.cpad_dy = static_cast<float>(cp.dy > 0 ? (cp.dy - kDeadzone) : (cp.dy + kDeadzone)) /
                     static_cast<float>(156 - kDeadzone);
        in.cpad_scroll_y = -in.cpad_dy * 5.0f;
    } else {
        in.cpad_dy       = 0.0f;
        in.cpad_scroll_y = 0.0f;
    }

    const uint32_t masks[4] = {KEY_DUP, KEY_DDOWN, KEY_DLEFT, KEY_DRIGHT};
    in.repeat = 0;
    for (int i = 0; i < 4; ++i) {
        if (in.down & masks[i]) {
            in.repeat |= masks[i];
            g_rep_frames[i] = 1;
        } else if (in.held & masks[i]) {
            ++g_rep_frames[i];
            if (g_rep_frames[i] >= kRepeatDelay &&
                ((g_rep_frames[i] - kRepeatDelay) % kRepeatInterval == 0)) {
                in.repeat |= masks[i];
            }
        } else {
            g_rep_frames[i] = 0;
        }
    }
#else
    (void)in;
#endif
}

bool swkbd_prompt(const char* hint, const std::string& initial, std::string& out, int max_chars) {
#ifdef __3DS__
    if (max_chars < 4) max_chars = 4;
    if (max_chars > 512) max_chars = 512;

    static char buf[520];
    std::memset(buf, 0, sizeof(buf));

    SwkbdState swkbd{};
    swkbdInit(&swkbd, SWKBD_TYPE_NORMAL, 2, max_chars);
    swkbdSetValidation(&swkbd, SWKBD_ANYTHING, 0, 0);
    if (hint && hint[0]) swkbdSetHintText(&swkbd, hint);
    if (!initial.empty()) swkbdSetInitialText(&swkbd, initial.c_str());
    swkbdSetButton(&swkbd, SWKBD_BUTTON_LEFT,  "Iptal", false);
    swkbdSetButton(&swkbd, SWKBD_BUTTON_RIGHT, "Tamam", true);
    swkbdSetFeatures(&swkbd, SWKBD_DARKEN_TOP_SCREEN);

    SwkbdButton btn = swkbdInputText(&swkbd, buf, static_cast<size_t>(max_chars + 1));
    C2D_Prepare();
    hidScanInput();

    if (btn == SWKBD_BUTTON_CONFIRM) {
        out = buf;
        return true;
    }
    return false;
#else
    (void)hint; (void)initial; (void)out; (void)max_chars;
    return false;
#endif
}

} // namespace input
} // namespace medsim3ds
