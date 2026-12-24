#include "audio/audio.hpp"
#include "net/gemini_client.hpp"
#include "storage/case_store.hpp"
#include "ui/app_ui.hpp"
#include "ui/font.hpp"
#include "ui/primitives.hpp"
#include "ui/theme.hpp"

#include <cmath>

#ifdef __3DS__
#include <3ds.h>
#include <citro2d.h>

u32 __stacksize__ = 128 * 1024;

namespace {
medsim3ds::UiContext* g_ui_ctx = nullptr;
aptHookCookie g_apt_cookie;

void on_apt_hook(APT_HookType hook, void* /*param*/) {
    if (!g_ui_ctx) return;
    if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP || hook == APTHOOK_ONEXIT) {
        medsim3ds::app_ui::on_suspend(*g_ui_ctx);
    }
}
} // namespace

int main(int /*argc*/, char* /*argv*/[]) {
    gfxInitDefault();
    gfxSet3D(true);
    romfsInit();
    bool ptmu_ok = R_SUCCEEDED(ptmuInit());
    medsim3ds::net::init();

    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top_left  = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* top_right = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
    C3D_RenderTarget* bottom    = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    medsim3ds::font::init();
    medsim3ds::audio::init();

    static medsim3ds::UiContext ctx{};
    ctx.ptmu_ready = ptmu_ok;
    g_ui_ctx       = &ctx;
    aptHook(&g_apt_cookie, on_apt_hook, nullptr);

    medsim3ds::app_ui::init(ctx, medsim3ds::storage::kDefaultRoot);

    while (aptMainLoop() && !ctx.should_exit) {
        medsim3ds::app_ui::update(ctx);

        const auto tokens = medsim3ds::theme::make_tokens(ctx.config.theme);
        const u32 clear   = tokens.bg.abgr;
        float slider      = ctx.config.depth_3d ? osGet3DSliderState() : 0.0f;
        int stereo_px     = static_cast<int>(std::lround(slider * 3.0f));

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(top_left, clear);
        C2D_SceneBegin(top_left);
        medsim3ds::app_ui::render_top(ctx, -stereo_px);

        if (stereo_px > 0) {
            C2D_TargetClear(top_right, clear);
            C2D_SceneBegin(top_right);
            medsim3ds::app_ui::render_top(ctx, stereo_px);
        }

        C2D_TargetClear(bottom, clear);
        C2D_SceneBegin(bottom);
        medsim3ds::app_ui::render_bottom(ctx);

        C3D_FrameEnd(0);
    }

    medsim3ds::app_ui::shutdown(ctx);
    aptUnhook(&g_apt_cookie);
    g_ui_ctx = nullptr;

    medsim3ds::audio::exit();
    medsim3ds::font::exit();
    C2D_Fini();
    C3D_Fini();
    medsim3ds::net::exit();
    if (ptmu_ok) ptmuExit();
    romfsExit();
    gfxExit();
    return 0;
}
#else
int main() { return 0; }
#endif
