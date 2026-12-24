#include "app_ui.hpp"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#ifdef __3DS__
#include <3ds.h>
#else
#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_DRIGHT (1u << 4)
#define KEY_DLEFT  (1u << 5)
#define KEY_DUP    (1u << 6)
#define KEY_DDOWN  (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)
#define KEY_X      (1u << 10)
#define KEY_Y      (1u << 11)
#define KEY_ZL     (1u << 14)
#define KEY_ZR     (1u << 15)
#endif

namespace medsim3ds {
namespace app_ui {

namespace {

void poll_telemetry(UiContext& ctx) {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    if (lt) {
        ctx.clock_hour = lt->tm_hour;
        ctx.clock_min  = lt->tm_min;
    }
#ifdef __3DS__
    if (ctx.ptmu_ready) {
        u8 lvl = 5, chg = 0;
        if (R_SUCCEEDED(PTMU_GetBatteryLevel(&lvl))) ctx.battery_level = lvl;
        if (R_SUCCEEDED(PTMU_GetBatteryChargeState(&chg))) ctx.charging = (chg != 0);
    }
#endif
}

void handle_completed_ai_job(UiContext& ctx, net::ReqKind kind, const net::GeminiResult& res) {
    if (kind == net::ReqKind::TestPing) {
        if (res.ok) {
            ctx.ping_status = "✓ BAĞLANTI BAŞARILI! Gemini API yanıt verdi!";
            ctx.show_toast("Gemini API bağlantısı doğrulandı!");
            audio::play_confirm(ctx.config.sound_enabled);
        } else {
            ctx.ping_status = "✕ " + res.error_msg;
            ctx.show_toast("Bağlantı başarısız — detayı üstte gör.");
            audio::play_error(ctx.config.sound_enabled);
        }
        return;
    }

    if (kind == net::ReqKind::OpenWorldAction) {
        if (!ctx.sim.active || ctx.sim.finished) return;
        if (res.ok) {
            std::string err;
            if (sim::apply_ai_arbiter_json(ctx.active_case(), ctx.sim, res.text, err)) {
                ctx.show_toast("AI klinik yanıtı güncellendi!");
                audio::play_confirm(ctx.config.sound_enabled);
            } else {
                sim::add_chart(ctx.sim, "SİSTEM", "AI JSON ayrıştırma uyarısı: " + err, Urgency::Caution);
                audio::play_error(ctx.config.sound_enabled);
            }
        } else {
            sim::add_chart(ctx.sim, "SİSTEM", res.error_msg, Urgency::Caution);
            ctx.show_toast("Ağ/API hatası — tekrar dene.");
            audio::play_error(ctx.config.sound_enabled);
        }
        return;
    }

    if (kind == net::ReqKind::GenerateCase) {
        if (!res.ok) {
            ctx.gen_status = "✕ " + res.error_msg;
            ctx.show_toast("Vaka üretilemedi!");
            audio::play_error(ctx.config.sound_enabled);
            return;
        }
        CaseBlueprint bp{};
        std::string err;
        if (!storage::parse_case_blueprint_json(res.text, bp, err)) {
            ctx.gen_status = "✕ Şablon doğrulama hatası: " + err;
            ctx.show_toast("AI şablonu doğrulanamadı, tekrar dene.");
            audio::play_error(ctx.config.sound_enabled);
            return;
        }
        bp.specialty  = ctx.gen_spec;
        bp.difficulty = ctx.gen_diff;
        if (!storage::save_ai_case(bp, ctx.storage_root)) {
            ctx.gen_status = "✕ SD karta kaydedilemedi!";
            audio::play_error(ctx.config.sound_enabled);
            return;
        }
        ctx.cases.push_back(bp);
        ++ctx.stats.ai_cases_created;
        ctx.dirty_save = true;
        persist_if_dirty(ctx);
        ctx.gen_status = "✓ " + bp.id + " (" + bp.title + ") KALICI kaydedildi! Açılıyor...";
        audio::play_confirm(ctx.config.sound_enabled);
        launch_case(ctx, ctx.cases.size() - 1);
        return;
    }

    if (kind == net::ReqKind::DebriefEval) {
        if (res.ok && ctx.sim.finished) {
            sim::apply_ai_debrief_json(ctx.sim, res.text);
        }
    }
}

void update_settings_modal(UiContext& ctx) {
    constexpr int kCount = 8;
    const InputState& in = ctx.input;
    if (in.down & (KEY_B | KEY_START)) { persist_if_dirty(ctx); ctx.modal = UiModal::None; return; }
    if ((in.repeat & KEY_DDOWN) && ctx.modal_cursor + 1 < kCount) { ++ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if ((in.repeat & KEY_DUP)   && ctx.modal_cursor > 0)          { --ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }

    int dir = (in.down & (KEY_A | KEY_DRIGHT)) ? 1 : ((in.down & KEY_DLEFT) ? -1 : 0);
    if (in.touch_up) {
        if (Rect{8, 4, 52, 20}.contains(in.last_tx, in.last_ty)) { persist_if_dirty(ctx); ctx.modal = UiModal::None; return; }
        for (int i = 0; i < kCount; ++i) {
            if (Rect{10, 31 + i * 24, 300, 22}.contains(in.last_tx, in.last_ty)) { ctx.modal_cursor = i; dir = 1; break; }
        }
    }
    if (dir != 0) {
        audio::play_tick(ctx.config.sound_enabled);
        if (ctx.modal_cursor == 0) {
            std::string k;
            if (input::swkbd_prompt("Gemini API Anahtarı (AIza...)", ctx.api_key, k, 96)) {
                ctx.api_key = k;
                storage::save_api_key(ctx.api_key, ctx.storage_root);
                ctx.show_toast("API anahtarı api_key.txt'ye kaydedildi!");
            }
        } else if (ctx.modal_cursor == 1) {
            if (!ctx.has_api_key()) {
                ctx.ping_status = "Önce API anahtarını gir (satır 1 veya api_key.txt)!";
                audio::play_error(ctx.config.sound_enabled);
            } else if (!net::is_busy()) {
                ctx.ping_status = "Gemini API test ediliyor...";
                net::start_async(net::ReqKind::TestPing, ctx.api_key,
                                 net::choose_model(ctx.config.api_profile, false),
                                 ai::ping_system_prompt(), ai::ping_user_prompt(),
                                 ctx.config.ssl_verify, 128);
            }
        } else if (ctx.modal_cursor == 2) {
            ctx.config.api_profile = static_cast<ApiProfile>((static_cast<int>(ctx.config.api_profile) + (dir > 0 ? 1 : 2)) % kApiProfileCount);
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 3) {
            ctx.config.ssl_verify = !ctx.config.ssl_verify;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 4) {
            ctx.config.theme = static_cast<ThemeMode>((static_cast<int>(ctx.config.theme) + (dir > 0 ? 1 : (kThemeCount - 1))) % kThemeCount);
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 5) {
            ctx.config.sound_enabled = !ctx.config.sound_enabled;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 6) {
            ctx.modal = UiModal::ControlsHelp;
            return;
        } else if (ctx.modal_cursor == 7) {
            persist_if_dirty(ctx);
            ctx.should_exit = true;
        }
        persist_if_dirty(ctx);
    }
}

void render_header(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kHeaderHeight, t.surface);
    ui::hline(0, theme::kHeaderHeight - 1, theme::kBottomWidth, t.border);

    const char* ttl = "Vaka Kütüphanesi";
    if (ctx.screen == AppScreen::CaseFactory) ttl = "AI Vaka Fabrikası";
    else if (ctx.screen == AppScreen::SimRoom) ttl = ctx.sim.finished ? "OSCE Karne & Özet" : "Canlı Resüsitasyon";
    font::draw_line(ttl, 8.0f, 6.0f, 0.60f, true, t.text_primary, font::Align::Left, 186.0f);

    ui::draw_card(200, 3, 66, 20, ctx.has_api_key() ? t.ok : t.warn, t.bg, t.surface);
    font::draw_line(ctx.has_api_key() ? "API ✓" : "API Gir", 233.0f, 6.0f, 0.48f, true, ctx.has_api_key() ? t.ok : t.warn, font::Align::Center, 62.0f);

    ui::draw_card(270, 3, 44, 20, t.border, t.bg, t.surface);
    font::draw_line("Ayar", 292.0f, 6.0f, 0.50f, true, t.text_secondary, font::Align::Center, 40.0f);
}

void render_library_bottom(const UiContext& ctx, const ThemeTokens& t) {
    Color ink = theme::ink_on_accent(t.mode);
    // Top filter pills + [+ AI Vaka Üret] button!
    static constexpr const char* kFil[3] = {"Tümü", "Yerleşik", "AI Vaka"};
    for (int f = 0; f < 3; ++f) {
        bool act = (ctx.lib_filter == f);
        int fx = 8 + f * 66;
        ui::draw_card(fx, 30, 62, 20, act ? t.accent : t.border, act ? t.accent : t.surface, t.bg);
        if (act && ctx.lib_bar_focus) draw_focus_ring(fx, 30, 62, 20, t.warn);
        font::draw_line(kFil[f], static_cast<float>(fx + 31), 34.0f, 0.48f, act, act ? ink : t.text_secondary, font::Align::Center, 58.0f);
    }
    ui::draw_card(208, 30, 104, 20, t.ok, t.ok, t.bg);
    font::draw_line("+ AI Vaka (X)", 260.0f, 34.0f, 0.48f, true, ink, font::Align::Center, 98.0f);

    auto list = ctx.filtered_cases();
    int cnt = static_cast<int>(list.size());
    if (cnt == 0) {
        font::draw_line("Bu filtrede vaka yok. X ile yeni AI vaka üret!", 160.0f, 128.0f, 0.52f, false, t.text_muted, font::Align::Center, 290.0f);
        return;
    }

    constexpr int kVis = 4;
    for (int v = 0; v < kVis; ++v) {
        int idx = ctx.lib_scroll + v;
        if (idx >= cnt) break;
        const auto& bp = ctx.cases[list[static_cast<size_t>(idx)]];
        int y = 56 + v * 39;
        bool sel = (!ctx.lib_bar_focus && idx == ctx.lib_cursor);
        int best = ctx.stats.best_score_for(bp.id);
        Color bc = bp.is_ai_generated ? t.ok : t.accent;

        ui::draw_card(8, y, 304, 36, sel ? bc : t.border, sel ? t.surface_alt : t.surface, t.bg);
        if (sel) draw_focus_ring(8, y, 304, 36, t.warn);
        ui::fill_rect(9, y + 4, 3, 28, bc);
        font::draw_line(bp.title.c_str(), 18.0f, static_cast<float>(y + 4), 0.54f, sel, t.text_primary, font::Align::Left, 224.0f);
        char sub[56];
        std::snprintf(sub, sizeof(sub), "%s · %s · %d%s", specialty_name_tr(bp.specialty), difficulty_name_tr(bp.difficulty), bp.age, bp.sex.c_str());
        font::draw_line(sub, 18.0f, static_cast<float>(y + 20), 0.44f, false, t.text_muted, font::Align::Left, 220.0f);

        if (best >= 0) {
            char bs[16];
            std::snprintf(bs, sizeof(bs), "%%%d ✓", best);
            font::draw_line(bs, 304.0f, static_cast<float>(y + 10), 0.52f, true, best >= 75 ? t.ok : t.warn, font::Align::Right, 58.0f);
        } else {
            font::draw_line(bp.is_ai_generated ? "AI →" : "Aç →", 304.0f, static_cast<float>(y + 10), 0.50f, true, bc, font::Align::Right, 58.0f);
        }
    }
    if (cnt > kVis) {
        int th = kVis * 39 - 4;
        int bh = std::max(14, (th * kVis) / cnt);
        int by = 56 + ((th - bh) * ctx.lib_scroll) / std::max(1, cnt - kVis);
        ui::fill_rect(315, by, 2, bh, t.border_strong);
    }
    font::draw_line("A: Vakayı Başlat · X: Yeni Kalıcı AI Vaka Üret · START: API/Ayar", 160.0f, 218.0f, 0.44f, false, t.text_muted, font::Align::Center, 308.0f);
}

void render_factory_bottom(const UiContext& ctx, const ThemeTokens& t) {
    Color ink = theme::ink_on_accent(t.mode);
    ui::draw_card(8, 30, 64, 20, t.border, t.surface, t.bg);
    font::draw_line("← Geri", 40.0f, 34.0f, 0.50f, true, t.text_primary, font::Align::Center, 58.0f);
    font::draw_line("Yeni Kalıcı Vaka Ayarları", 196.0f, 34.0f, 0.54f, true, t.accent, font::Align::Center, 220.0f);

    auto draw_row = [&](int row, const char* lbl, const char* val, Color vc) {
        int y = 58 + row * 34;
        bool sel = (ctx.gen_cursor == row);
        ui::draw_card(8, y, 304, 30, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        if (sel) draw_focus_ring(8, y, 304, 30, t.warn);
        font::draw_line(lbl, 16.0f, static_cast<float>(y + 8), 0.52f, sel, t.text_primary, font::Align::Left, 114.0f);
        font::draw_line(val, 304.0f, static_cast<float>(y + 8), 0.52f, true, vc, font::Align::Right, 174.0f);
    };

    draw_row(0, "1. Branş (←/→)",  specialty_name_tr(ctx.gen_spec), t.accent);
    draw_row(1, "2. Zorluk (←/→)", difficulty_name_tr(ctx.gen_diff), t.warn);
    draw_row(2, "3. Özel Konu (A)", ctx.gen_custom_topic.empty() ? "Rastgele (Dokun/A: Yaz)" : ctx.gen_custom_topic.c_str(), t.ok);

    bool busy = net::is_busy();
    Color bc = busy ? t.warn : t.ok;
    ui::draw_card(20, 166, 280, 36, bc, bc, t.bg);
    if (ctx.gen_cursor == 3) draw_focus_ring(20, 166, 280, 36, t.warn);
    font::draw_line(busy ? "Gemini Pro Vaka Üretiyor..." : "ÜRET & SD KARTA KALICI KAYDET (A)",
                    160.0f, 176.0f, 0.54f, true, ink, font::Align::Center, 270.0f);
    font::draw_line("Üretilen vaka kütüphanene eklenir ve çevrimdışı da çalışır!", 160.0f, 214.0f, 0.44f, false, t.text_muted, font::Align::Center, 304.0f);
}

void render_settings_modal(const UiContext& ctx, const ThemeTokens& t) {
    constexpr int kCount = 8;
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 28, t.surface);
    ui::hline(0, 27, theme::kBottomWidth, t.border);

    ui::draw_card(8, 4, 52, 20, t.border, t.bg, t.surface);
    font::draw_line("← Geri", 34.0f, 7.0f, 0.56f, true, t.text_primary, font::Align::Center, 46.0f);
    font::draw_line("Ayarlar · MedSim3DS v1.0", 184.0f, 7.0f, 0.60f, true, t.text_primary, font::Align::Center, 220.0f);

    const char* labels[kCount] = {
        "Gemini API Anahtarı", "API Bağlantısını Test Et", "AI Model Profili",
        "TLS SSL Doğrulama", "Klinik Tema (12)", "Sesler & Oskültasyon",
        "Tuş Kısayolları Rehberi", "Kaydet ve Çık"
    };
    const char* vals[kCount] = {
        ctx.has_api_key() ? "Kayıtlı ✓ (Değiştir)" : "GİRİLMEDİ (A)",
        net::is_busy() ? "Test Ediliyor..." : "Test Et (A)",
        api_profile_name(ctx.config.api_profile),
        ctx.config.ssl_verify ? "Açık (GTS)" : "Kapalı",
        theme::theme_name_tr(ctx.config.theme),
        ctx.config.sound_enabled ? "Açık" : "Kapalı",
        "Göster →", "Çıkış"
    };
    for (int i = 0; i < kCount; ++i) {
        bool sel = (ctx.modal_cursor == i);
        bool dng = (i == 7);
        int y = 31 + i * 24;
        ui::draw_card(10, y, 300, 22, sel ? (dng ? t.danger : t.accent) : t.border, sel ? t.surface_alt : t.surface, t.bg);
        if (sel) draw_focus_ring(10, y, 300, 22, t.warn);
        font::draw_line(labels[i], 18.0f, static_cast<float>(y + 4), 0.50f, sel, dng ? t.danger : t.text_primary, font::Align::Left, 168.0f);
        font::draw_line(vals[i], 302.0f, static_cast<float>(y + 4), 0.50f, true, dng ? t.danger : (i == 0 && !ctx.has_api_key() ? t.warn : t.accent), font::Align::Right, 128.0f);
    }
    font::draw_line("Anahtar sdmc:/3ds/MedSim3DS/api_key.txt içinde saklanır", 160.0f, 226.0f, 0.43f, false, t.text_muted, font::Align::Center, 308.0f);
}

void render_controls_help_modal(const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 28, t.surface);
    ui::hline(0, 27, theme::kBottomWidth, t.border);
    ui::draw_card(8, 4, 52, 20, t.border, t.bg, t.surface);
    font::draw_line("← Geri", 34.0f, 7.0f, 0.56f, true, t.text_primary, font::Align::Center, 46.0f);
    font::draw_line("MedSim3DS Tuş Rehberi", 186.0f, 7.0f, 0.60f, true, t.accent, font::Align::Center, 224.0f);

    ui::draw_card(10, 34, 300, 176, t.border, t.surface, t.bg);
    static constexpr const char* kKeys[7] = {
        "L / R: 8 Full Code Paneli Arası Geçiş",
        "Y: Üst Ekran (Monitör/12-Der/Sonuç/Muayene/Chart)",
        "X: Açık Dünya Serbest AI Soru / Test / Doz Emri!",
        "D-Pad ↑/↓: Liste · ←/→: Filtre / 12 Müdahale Kat.",
        "A: Seç / Uygula / Muayene Et · B: Geri",
        "Kütüphanede X: Yeni Kalıcı AI Vaka Üret!",
        "START: Gemini API Anahtarı, Model & Tema Ayarları"
    };
    for (int i = 0; i < 7; ++i) {
        font::draw_line(kKeys[i], 18.0f, static_cast<float>(44 + i * 22), 0.49f, i == 2 || i == 6,
                        (i == 2 || i == 6) ? t.accent : t.text_primary, font::Align::Left, 284.0f);
    }
    font::draw_line("B veya dokunarak dön", 160.0f, 220.0f, 0.48f, false, t.text_muted, font::Align::Center, 280.0f);
}

} // namespace

void persist_if_dirty(UiContext& ctx) {
    if (ctx.dirty_save) {
        storage::save_all(ctx.config, ctx.stats, ctx.storage_root);
        ctx.dirty_save = false;
    }
}

void reload_case_library(UiContext& ctx) {
    ctx.cases = builtin::build_builtin_cases();
    auto ai_cases = storage::load_all_ai_cases(ctx.storage_root);
    for (auto& c : ai_cases) ctx.cases.push_back(std::move(c));
}

void launch_case(UiContext& ctx, size_t case_idx) {
    if (ctx.cases.empty()) return;
    ctx.active_case_i = (case_idx < ctx.cases.size()) ? case_idx : 0u;
    sim::start_case(ctx.active_case(), ctx.sim);
    ctx.screen       = AppScreen::SimRoom;
    ctx.top_view     = TopViewMode::Monitor;
    ctx.panel        = SimPanel::Patient;
    ctx.panel_cursor = 0;
    ctx.panel_scroll = 0;
    ctx.handoff_row  = 0;
}

void send_open_world_prompt(UiContext& ctx, const std::string& ctx_tag, const std::string& hint_tr) {
    if (!ctx.has_api_key()) {
        ctx.show_toast("Önce START -> Ayarlar'dan Gemini API anahtarı gir!");
        audio::play_error(ctx.config.sound_enabled);
        return;
    }
    if (net::is_busy()) {
        ctx.show_toast("Önceki Gemini AI isteği devam ediyor...");
        return;
    }
    std::string user_cmd;
    if (!input::swkbd_prompt(hint_tr.c_str(), "", user_cmd, 96) || user_cmd.empty()) return;

    std::string clean_cmd = text::sanitize_for_3ds(user_cmd, 120);
    sim::add_chart(ctx.sim, "DOKTOR", "[" + ctx_tag + "] " + clean_cmd, Urgency::Info);
    net::start_async(
        net::ReqKind::OpenWorldAction,
        ctx.api_key,
        net::choose_model(ctx.config.api_profile, false),
        ai::open_world_system_prompt(),
        ai::open_world_user_prompt(ctx.active_case(), ctx.sim, ctx_tag, clean_cmd),
        ctx.config.ssl_verify,
        700
    );
    ctx.show_toast("Gemini AI yanıtı bekleniyor...");
    audio::play_confirm(ctx.config.sound_enabled);
}

void init(UiContext& ctx, const std::string& root_dir) {
    ctx.storage_root = root_dir;
    input::init(ctx.input);
    poll_telemetry(ctx);
    storage::load_all(ctx.config, ctx.stats, ctx.storage_root);
    ctx.api_key = storage::load_api_key(ctx.storage_root);
    reload_case_library(ctx);
}

void shutdown(UiContext& ctx) { persist_if_dirty(ctx); }
void on_suspend(UiContext& ctx) { persist_if_dirty(ctx); }

void update(UiContext& ctx) {
    ++ctx.frame_tick;
    ctx.sim_time += (1.0 / 60.0);
    if (ctx.toast_frames > 0) --ctx.toast_frames;
    if ((ctx.frame_tick % 120u) == 0u) poll_telemetry(ctx);

    // Poll async background Gemini API jobs every frame (non-blocking 60 FPS!)
    net::ReqKind done_k = net::ReqKind::None;
    net::GeminiResult done_r{};
    if (net::poll_result(done_k, done_r)) {
        handle_completed_ai_job(ctx, done_k, done_r);
    }

    input::poll(ctx.input);
    const InputState& in = ctx.input;

    if (ctx.modal == UiModal::ControlsHelp) {
        if ((in.down & (KEY_B | KEY_A | KEY_START)) || in.touch_up) {
            ctx.modal = UiModal::Settings; audio::play_tick(ctx.config.sound_enabled);
        }
        return;
    }
    if (ctx.modal == UiModal::Settings) { update_settings_modal(ctx); return; }

    if (in.down & KEY_START) {
        ctx.modal = UiModal::Settings; ctx.modal_cursor = 0;
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }

    if (in.touch_up) {
        if (Rect{200, 3, 66, 20}.contains(in.last_tx, in.last_ty)) {
            ctx.modal = UiModal::Settings; ctx.modal_cursor = 0;
            audio::play_tick(ctx.config.sound_enabled); return;
        }
        if (Rect{270, 3, 44, 20}.contains(in.last_tx, in.last_ty)) {
            ctx.modal = UiModal::Settings; ctx.modal_cursor = 0;
            audio::play_tick(ctx.config.sound_enabled); return;
        }
    }

    // ---- SCREEN 1: CASE LIBRARY ----
    if (ctx.screen == AppScreen::Library) {
        if (in.down & KEY_X) {
            ctx.screen = AppScreen::CaseFactory; ctx.gen_cursor = 0;
            audio::play_tick(ctx.config.sound_enabled); return;
        }
        auto list = ctx.filtered_cases();
        int cnt = static_cast<int>(list.size());
        if (in.down & KEY_DLEFT)  { ctx.lib_filter = (ctx.lib_filter + 2) % 3; ctx.lib_cursor = 0; ctx.lib_scroll = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.down & KEY_DRIGHT) { ctx.lib_filter = (ctx.lib_filter + 1) % 3; ctx.lib_cursor = 0; ctx.lib_scroll = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.repeat & KEY_DDOWN) {
            if (ctx.lib_bar_focus) { ctx.lib_bar_focus = false; audio::play_tick(ctx.config.sound_enabled); }
            else if (ctx.lib_cursor + 1 < cnt) { ++ctx.lib_cursor; audio::play_tick(ctx.config.sound_enabled); }
        }
        if (in.repeat & KEY_DUP) {
            if (!ctx.lib_bar_focus && ctx.lib_cursor > 0) { --ctx.lib_cursor; audio::play_tick(ctx.config.sound_enabled); }
            else if (!ctx.lib_bar_focus && ctx.lib_cursor == 0) { ctx.lib_bar_focus = true; audio::play_tick(ctx.config.sound_enabled); }
        }
        if (ctx.lib_cursor < ctx.lib_scroll) ctx.lib_scroll = ctx.lib_cursor;
        if (ctx.lib_cursor >= ctx.lib_scroll + 4) ctx.lib_scroll = ctx.lib_cursor - 3;

        if ((in.down & KEY_A) && !ctx.lib_bar_focus && cnt > 0) {
            launch_case(ctx, list[static_cast<size_t>(ctx.lib_cursor)]);
            audio::play_confirm(ctx.config.sound_enabled);
            return;
        }
        if (in.touch_up) {
            for (int f = 0; f < 3; ++f) {
                if (Rect{8 + f * 66, 30, 62, 20}.contains(in.last_tx, in.last_ty)) {
                    ctx.lib_filter = f; ctx.lib_cursor = 0; ctx.lib_scroll = 0; ctx.lib_bar_focus = false;
                    audio::play_tick(ctx.config.sound_enabled); return;
                }
            }
            if (Rect{208, 30, 104, 20}.contains(in.last_tx, in.last_ty)) {
                ctx.screen = AppScreen::CaseFactory; ctx.gen_cursor = 0; audio::play_tick(ctx.config.sound_enabled); return;
            }
            for (int v = 0; v < 4; ++v) {
                int idx = ctx.lib_scroll + v;
                if (idx >= cnt) break;
                if (Rect{8, 56 + v * 39, 304, 36}.contains(in.last_tx, in.last_ty)) {
                    ctx.lib_bar_focus = false;
                    if (ctx.lib_cursor == idx) {
                        launch_case(ctx, list[static_cast<size_t>(idx)]);
                        audio::play_confirm(ctx.config.sound_enabled);
                    } else {
                        ctx.lib_cursor = idx; audio::play_tick(ctx.config.sound_enabled);
                    }
                    return;
                }
            }
        }
        return;
    }

    // ---- SCREEN 2: INFINITE PERMANENT AI CASE FACTORY ----
    if (ctx.screen == AppScreen::CaseFactory) {
        if (in.down & KEY_B) { ctx.screen = AppScreen::Library; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.repeat & KEY_DUP)   { if (ctx.gen_cursor > 0) --ctx.gen_cursor; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.repeat & KEY_DDOWN) { if (ctx.gen_cursor < 3) ++ctx.gen_cursor; audio::play_tick(ctx.config.sound_enabled); return; }

        int dir = (in.down & KEY_DRIGHT) ? 1 : ((in.down & KEY_DLEFT) ? -1 : 0);
        if (dir != 0) {
            audio::play_tick(ctx.config.sound_enabled);
            if (ctx.gen_cursor == 0) ctx.gen_spec = static_cast<Specialty>((static_cast<int>(ctx.gen_spec) + dir + kSpecialtyCount) % kSpecialtyCount);
            if (ctx.gen_cursor == 1) ctx.gen_diff = static_cast<Difficulty>((static_cast<int>(ctx.gen_diff) + dir + kDifficultyCount) % kDifficultyCount);
            return;
        }

        auto start_gen = [&]() {
            if (!ctx.has_api_key()) {
                ctx.gen_status = "Önce START -> Ayarlar'dan Gemini API anahtarını gir!";
                audio::play_error(ctx.config.sound_enabled); return;
            }
            if (net::is_busy()) return;
            std::vector<std::string> titles;
            for (const auto& c : ctx.cases) titles.push_back(c.title);
            ctx.gen_status = "Gemini Pro yeni vaka JSON'u hazırlıyor...";
            net::start_async(
                net::ReqKind::GenerateCase,
                ctx.api_key,
                net::choose_model(ctx.config.api_profile, true),
                ai::case_factory_system_prompt(),
                ai::case_factory_user_prompt(ctx.gen_spec, ctx.gen_diff, ctx.gen_custom_topic, titles),
                ctx.config.ssl_verify,
                2200
            );
            audio::play_confirm(ctx.config.sound_enabled);
        };

        if (in.down & KEY_A) {
            if (ctx.gen_cursor == 0) { ctx.gen_spec = static_cast<Specialty>((static_cast<int>(ctx.gen_spec) + 1) % kSpecialtyCount); audio::play_tick(ctx.config.sound_enabled); }
            else if (ctx.gen_cursor == 1) { ctx.gen_diff = static_cast<Difficulty>((static_cast<int>(ctx.gen_diff) + 1) % kDifficultyCount); audio::play_tick(ctx.config.sound_enabled); }
            else if (ctx.gen_cursor == 2) {
                std::string topic;
                if (input::swkbd_prompt("Özel vaka konusu (boş = rastgele):", ctx.gen_custom_topic, topic, 64)) {
                    ctx.gen_custom_topic = text::sanitize_for_3ds(topic, 64);
                }
            } else start_gen();
            return;
        }
        if (in.touch_up) {
            if (Rect{8, 30, 64, 20}.contains(in.last_tx, in.last_ty)) { ctx.screen = AppScreen::Library; audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{8, 58, 304, 30}.contains(in.last_tx, in.last_ty)) { ctx.gen_cursor = 0; ctx.gen_spec = static_cast<Specialty>((static_cast<int>(ctx.gen_spec) + 1) % kSpecialtyCount); audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{8, 92, 304, 30}.contains(in.last_tx, in.last_ty)) { ctx.gen_cursor = 1; ctx.gen_diff = static_cast<Difficulty>((static_cast<int>(ctx.gen_diff) + 1) % kDifficultyCount); audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{8, 126, 304, 30}.contains(in.last_tx, in.last_ty)) {
                ctx.gen_cursor = 2;
                std::string topic;
                if (input::swkbd_prompt("Özel vaka konusu (boş = rastgele):", ctx.gen_custom_topic, topic, 64)) {
                    ctx.gen_custom_topic = text::sanitize_for_3ds(topic, 64);
                }
                return;
            }
            if (Rect{20, 166, 280, 36}.contains(in.last_tx, in.last_ty)) { ctx.gen_cursor = 3; start_gen(); return; }
        }
        return;
    }

    // ---- SCREEN 3: LIVE FULL CODE SIMULATION ROOM ----
    update_sim_room(ctx);
}

void render_bottom(const UiContext& ctx) {
    ThemeTokens t = theme::make_tokens(ctx.config.theme);

    if (ctx.modal == UiModal::ControlsHelp) { render_controls_help_modal(t); return; }
    if (ctx.modal == UiModal::Settings)     { render_settings_modal(ctx, t); return; }

    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    render_header(ctx, t);

    if (ctx.screen == AppScreen::Library)          render_library_bottom(ctx, t);
    else if (ctx.screen == AppScreen::CaseFactory) render_factory_bottom(ctx, t);
    else                                           render_sim_room_bottom(ctx, t);

    if (ctx.toast_frames > 0 && !ctx.toast_msg.empty()) {
        float tw = font::measure_width(ctx.toast_msg.c_str(), 0.50f, true) + 16.0f;
        if (tw > 296.0f) tw = 296.0f;
        int w = static_cast<int>(tw);
        int x = (theme::kBottomWidth - w) / 2;
        ui::draw_card(x, 184, w, 22, t.accent, t.surface, t.bg);
        font::draw_line(ctx.toast_msg.c_str(), 160.0f, 189.0f, 0.50f, true, t.text_primary, font::Align::Center, static_cast<float>(w - 10));
    }
}

} // namespace app_ui
} // namespace medsim3ds
