#include "app_ui.hpp"

#include <algorithm>
#include <cstdio>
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

std::vector<size_t> filtered_invs(int filter) {
    std::vector<size_t> out;
    static constexpr const char* kG[4] = {"", "Yatakbaşı", "Lab", "Görüntü"};
    for (size_t i = 0; i < kInvestigationCount; ++i) {
        if (filter == 0 || std::string(kInvestigations[i].group) == kG[filter % 4]) out.push_back(i);
    }
    return out;
}

std::vector<size_t> filtered_intervs(IntervCat cat) {
    std::vector<size_t> out;
    for (size_t i = 0; i < kInterventionCount; ++i) {
        if (kInterventions[i].cat == cat) out.push_back(i);
    }
    return out;
}

void switch_panel(UiContext& ctx, SimPanel np) {
    ctx.panel        = np;
    ctx.panel_cursor = 0;
    ctx.panel_scroll = 0;
    ctx.panel_bar_foc = false;
    audio::play_tick(ctx.config.sound_enabled);
}

void trigger_handoff_finish(UiContext& ctx) {
    const auto& bp = ctx.active_case();
    std::string chosen_dx = "";
    if (!ctx.sim.differentials.empty()) {
        int di = std::clamp(ctx.sim.selected_dx_idx, 0, static_cast<int>(ctx.sim.differentials.size()) - 1);
        chosen_dx = ctx.sim.differentials[static_cast<size_t>(di)];
    } else if (!bp.differential_pool.empty()) {
        chosen_dx = bp.differential_pool[0];
    }

    sim::finalize_handoff(bp, ctx.sim, chosen_dx, ctx.sim.selected_dispo);
    ctx.stats.record_play(bp.id, ctx.sim.debrief.total_score);
    ctx.dirty_save = true;
    persist_if_dirty(ctx);
    ctx.debrief_tab = 0;
    audio::play_confirm(ctx.config.sound_enabled);

    // Optional live Gemini personalized OSCE evaluation if API key is present!
    if (ctx.has_api_key() && !net::is_busy()) {
        net::start_async(
            net::ReqKind::DebriefEval,
            ctx.api_key,
            net::choose_model(ctx.config.api_profile, true),
            ai::debrief_system_prompt(),
            ai::debrief_user_prompt(bp, ctx.sim),
            ctx.config.ssl_verify,
            450
        );
    }
}

} // namespace

void update_sim_room(UiContext& ctx) {
    const InputState& in = ctx.input;
    const auto& bp = ctx.active_case();

    // 1. TRIAGE INTRO CARD (Full Code Opening!)
    if (ctx.sim.in_triage_intro) {
        if (in.down & KEY_B) { ctx.screen = AppScreen::Library; ctx.sim.active = false; audio::play_tick(ctx.config.sound_enabled); return; }
        if ((in.down & KEY_A) || (in.touch_up && Rect{40, 174, 240, 34}.contains(in.last_tx, in.last_ty))) {
            ctx.sim.in_triage_intro = false;
            ctx.top_view = TopViewMode::Monitor;
            audio::play_confirm(ctx.config.sound_enabled);
            return;
        }
        if (in.touch_up && Rect{8, 30, 64, 20}.contains(in.last_tx, in.last_ty)) {
            ctx.screen = AppScreen::Library; ctx.sim.active = false; audio::play_tick(ctx.config.sound_enabled);
        }
        return;
    }

    // 2. DEBRIEFING REPORT (End of Case!)
    if (ctx.sim.finished) {
        if (in.down & (KEY_DLEFT | KEY_DRIGHT)) { ctx.debrief_tab = 1 - ctx.debrief_tab; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.down & KEY_A) { launch_case(ctx, ctx.active_case_i); audio::play_confirm(ctx.config.sound_enabled); return; }
        if (in.down & KEY_B) { ctx.screen = AppScreen::Library; ctx.sim.active = false; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.touch_up) {
            if (Rect{8,   30, 148, 20}.contains(in.last_tx, in.last_ty)) { ctx.debrief_tab = 0; audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{164, 30, 148, 20}.contains(in.last_tx, in.last_ty)) { ctx.debrief_tab = 1; audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{12,  204, 142, 28}.contains(in.last_tx, in.last_ty)) { launch_case(ctx, ctx.active_case_i); audio::play_confirm(ctx.config.sound_enabled); return; }
            if (Rect{166, 204, 142, 28}.contains(in.last_tx, in.last_ty)) { ctx.screen = AppScreen::Library; ctx.sim.active = false; audio::play_tick(ctx.config.sound_enabled); return; }
        }
        return;
    }

    // 3. GLOBAL IN-ROOM SHORTCUTS (Y: Top View · L/R: 8 Panels · SELECT: Library)
    if (in.down & KEY_Y) {
        ctx.top_view = static_cast<TopViewMode>((static_cast<int>(ctx.top_view) + 1) % kTopViewCount);
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }
    if (in.down & (KEY_L | KEY_ZL)) {
        switch_panel(ctx, static_cast<SimPanel>((static_cast<int>(ctx.panel) + kSimPanelCount - 1) % kSimPanelCount));
        return;
    }
    if (in.down & (KEY_R | KEY_ZR)) {
        switch_panel(ctx, static_cast<SimPanel>((static_cast<int>(ctx.panel) + 1) % kSimPanelCount));
        return;
    }

    // Touch on 2x4 Full Code Panel Tabs (y=28..70)
    if (in.touch_up) {
        for (int i = 0; i < kSimPanelCount; ++i) {
            int tx = 6 + (i % 4) * 78;
            int ty = 28 + (i / 4) * 20;
            if (Rect{tx, ty, 75, 18}.contains(in.last_tx, in.last_ty)) {
                switch_panel(ctx, static_cast<SimPanel>(i));
                return;
            }
        }
        // Bottom Open-World Free AI Button (y=212..236)
        if (Rect{8, 212, 224, 24}.contains(in.last_tx, in.last_ty)) {
            if (ctx.panel == SimPanel::Patient)          send_open_world_prompt(ctx, "HASTA", "Hastaya/yakınına serbest soru sor...");
            else if (ctx.panel == SimPanel::Exam)        send_open_world_prompt(ctx, "MUAYENE", "Özel muayene yaz (örn. Murphy, Dix-Hallpike)...");
            else if (ctx.panel == SimPanel::Investigate) send_open_world_prompt(ctx, "TETKİK", "Nadir test/görüntüleme iste (örn. Triptaz, MRV)...");
            else if (ctx.panel == SimPanel::Intervene)   send_open_world_prompt(ctx, "TEDAVİ", "Serbest ilaç/doz/girişim emri yaz...");
            else if (ctx.panel == SimPanel::Communicate) send_open_world_prompt(ctx, "KONSÜLT.", "Konsültana SBAR veya aileye mesaj yaz...");
            else if (ctx.panel == SimPanel::Differential) {
                std::string custom_dx;
                if (input::swkbd_prompt("Ayırıcı tanı ekle:", "", custom_dx, 48) && !custom_dx.empty()) {
                    sim::toggle_differential(ctx.sim, text::sanitize_for_3ds(custom_dx, 56));
                    audio::play_confirm(ctx.config.sound_enabled);
                }
            } else {
                send_open_world_prompt(ctx, "GENEL", "Serbest klinik komut/soru yaz...");
            }
            return;
        }
        if (Rect{238, 212, 74, 24}.contains(in.last_tx, in.last_ty)) {
            ctx.screen = AppScreen::Library; ctx.sim.active = false; audio::play_tick(ctx.config.sound_enabled); return;
        }
    }

    // X Button = Open-World Free AI Command for active panel!
    if (in.down & KEY_X) {
        if (ctx.panel == SimPanel::Patient)          send_open_world_prompt(ctx, "HASTA", "Hastaya/yakınına serbest soru sor...");
        else if (ctx.panel == SimPanel::Exam)        send_open_world_prompt(ctx, "MUAYENE", "Özel muayene yaz (örn. Murphy, Babinski)...");
        else if (ctx.panel == SimPanel::Investigate) send_open_world_prompt(ctx, "TETKİK", "Nadir tetkik iste (örn. ADAMTS13, MetHb)...");
        else if (ctx.panel == SimPanel::Intervene)   send_open_world_prompt(ctx, "TEDAVİ", "Serbest ilaç/doz/işlem yaz...");
        else if (ctx.panel == SimPanel::Communicate) send_open_world_prompt(ctx, "KONSÜLT.", "Konsültan veya aileye serbest mesaj yaz...");
        else if (ctx.panel == SimPanel::Differential) {
            std::string custom_dx;
            if (input::swkbd_prompt("Ayırıcı tanı ekle:", "", custom_dx, 48) && !custom_dx.empty()) {
                sim::toggle_differential(ctx.sim, text::sanitize_for_3ds(custom_dx, 56));
                audio::play_confirm(ctx.config.sound_enabled);
            }
        } else {
            send_open_world_prompt(ctx, "GENEL", "Serbest klinik komut/soru yaz...");
        }
        return;
    }

    // Helper for standard scrollable list panels (3 visible rows at y=74, 118, 162 -> h=40)
    auto handle_list = [&](int cnt, int y_start, int row_step, int vis, int& fired_idx) {
        fired_idx = -1;
        if (cnt <= 0) return;
        if (ctx.panel_cursor >= cnt) ctx.panel_cursor = cnt - 1;
        if ((in.repeat & KEY_DDOWN) && ctx.panel_cursor + 1 < cnt) { ++ctx.panel_cursor; audio::play_tick(ctx.config.sound_enabled); }
        if ((in.repeat & KEY_DUP)   && ctx.panel_cursor > 0)       { --ctx.panel_cursor; audio::play_tick(ctx.config.sound_enabled); }
        if (ctx.panel_cursor < ctx.panel_scroll) ctx.panel_scroll = ctx.panel_cursor;
        if (ctx.panel_cursor >= ctx.panel_scroll + vis) ctx.panel_scroll = ctx.panel_cursor - (vis - 1);
        if (in.down & KEY_A) { fired_idx = ctx.panel_cursor; return; }
        if (in.touch_up) {
            for (int v = 0; v < vis; ++v) {
                int idx = ctx.panel_scroll + v;
                if (idx >= cnt) break;
                if (Rect{8, y_start + v * row_step, 304, row_step - 3}.contains(in.last_tx, in.last_ty)) {
                    ctx.panel_cursor = idx;
                    fired_idx = idx;
                    return;
                }
            }
        }
    };

    // ---- PANEL 0: HASTA (Patient History, Attending Hint, Nurse Summary) ----
    if (ctx.panel == SimPanel::Patient) {
        int pick = -1;
        handle_list(6, 74, 33, 4, pick);
        if (pick >= 0) {
            if (pick == 0) sim::add_chart(ctx.sim, "HASTA", "Şikayet (HPI): " + bp.hx_hpi, Urgency::Info);
            else if (pick == 1) sim::add_chart(ctx.sim, "HASTA", "Özgeçmiş (PMH): " + bp.hx_pmh, Urgency::Info);
            else if (pick == 2) sim::add_chart(ctx.sim, "HASTA", "İlaçlar: " + bp.hx_meds, Urgency::Info);
            else if (pick == 3) sim::add_chart(ctx.sim, "HASTA", "Alerji & Sosyal: " + bp.hx_allergies + " · " + bp.hx_social, Urgency::Info);
            else if (pick == 4) sim::add_chart(ctx.sim, "UZMAN", "Attending İpucu: " + bp.attending_hint, Urgency::Caution);
            else                sim::add_chart(ctx.sim, "HEMŞİRE", "Hemşire Notu: " + bp.triage_note, Urgency::Info);
            audio::play_confirm(ctx.config.sound_enabled);
        }
        return;
    }

    // ---- PANEL 1: MUAYENE (11 Full Code Systems + Live ndsp Heart/Lung Audio!) ----
    if (ctx.panel == SimPanel::Exam) {
        int pick = -1;
        handle_list(kExamSystemCount, 74, 33, 4, pick);
        if (pick >= 0) {
            bool alarm = sim::perform_exam(bp, ctx.sim, pick);
            if (pick == 2) audio::play_heart_sound(ctx.config.sound_enabled, bp.heart_sound);
            else if (pick == 3) audio::play_lung_sound(ctx.config.sound_enabled, bp.lung_sound);
            else if (alarm) audio::play_alarm(ctx.config.sound_enabled);
            else audio::play_confirm(ctx.config.sound_enabled);
            if (pick == 4 || pick == 0 || pick == 9) ctx.top_view = TopViewMode::ExamVis;
        }
        return;
    }

    // ---- PANEL 2: STABİLİZE (12 ABCs) ----
    if (ctx.panel == SimPanel::Stabilize) {
        int pick = -1;
        handle_list(static_cast<int>(kStabilizeCount), 74, 33, 4, pick);
        if (pick >= 0) {
            bool alarm = sim::perform_stabilize(bp, ctx.sim, kStabilizeActions[static_cast<size_t>(pick)].id);
            if (alarm) audio::play_alarm(ctx.config.sound_enabled);
            else audio::play_confirm(ctx.config.sound_enabled);
        }
        return;
    }

    // ---- PANEL 3: AYIRICI TANI (Differential List) ----
    if (ctx.panel == SimPanel::Differential) {
        int pick = -1;
        handle_list(static_cast<int>(bp.differential_pool.size()), 74, 33, 4, pick);
        if (pick >= 0) {
            sim::toggle_differential(ctx.sim, bp.differential_pool[static_cast<size_t>(pick)]);
            audio::play_confirm(ctx.config.sound_enabled);
        }
        return;
    }

    // ---- PANEL 4: TETKİK (Investigations — Filter + 24 Tests) ----
    if (ctx.panel == SimPanel::Investigate) {
        if (in.down & KEY_DLEFT)  { ctx.inv_filter = (ctx.inv_filter + 3) % 4; ctx.panel_cursor = 0; ctx.panel_scroll = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.down & KEY_DRIGHT) { ctx.inv_filter = (ctx.inv_filter + 1) % 4; ctx.panel_cursor = 0; ctx.panel_scroll = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.touch_up && Rect{8, 72, 304, 18}.contains(in.last_tx, in.last_ty)) {
            int f = (in.last_tx - 8) / 76;
            if (f >= 0 && f < 4) { ctx.inv_filter = f; ctx.panel_cursor = 0; ctx.panel_scroll = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        }
        auto list = filtered_invs(ctx.inv_filter);
        int pick = -1;
        handle_list(static_cast<int>(list.size()), 94, 38, 3, pick);
        if (pick >= 0) {
            const auto& inv = kInvestigations[list[static_cast<size_t>(pick)]];
            bool alarm = sim::order_investigation(bp, ctx.sim, inv.id);
            if (std::string(inv.id) == "ecg12") ctx.top_view = TopViewMode::Ecg12;
            else ctx.top_view = TopViewMode::Results;
            if (alarm) audio::play_alarm(ctx.config.sound_enabled);
            else audio::play_confirm(ctx.config.sound_enabled);
        }
        return;
    }

    // ---- PANEL 5: MÜDAHALE (12 Full Code Categories, 54 Orders!) ----
    if (ctx.panel == SimPanel::Intervene) {
        auto shift_c = [&](int d) {
            ctx.interv_cat = static_cast<IntervCat>((static_cast<int>(ctx.interv_cat) + d + kIntervCatCount) % kIntervCatCount);
            ctx.panel_cursor = 0; ctx.panel_scroll = 0; audio::play_tick(ctx.config.sound_enabled);
        };
        if (in.down & KEY_DLEFT)  { shift_c(-1); return; }
        if (in.down & KEY_DRIGHT) { shift_c(1);  return; }
        if (in.touch_up && Rect{8, 72, 304, 18}.contains(in.last_tx, in.last_ty)) {
            shift_c(in.last_tx < 120 ? -1 : 1); return;
        }
        auto list = filtered_intervs(ctx.interv_cat);
        int pick = -1;
        handle_list(static_cast<int>(list.size()), 94, 38, 3, pick);
        if (pick >= 0) {
            const auto& iv = kInterventions[list[static_cast<size_t>(pick)]];
            bool alarm = sim::perform_intervention(bp, ctx.sim, iv.id);
            ctx.top_view = TopViewMode::Monitor;
            if (alarm || !ctx.sim.harmful_log.empty()) audio::play_alarm(ctx.config.sound_enabled);
            else audio::play_confirm(ctx.config.sound_enabled);
        }
        return;
    }

    // ---- PANEL 6: İLETİŞİM (12 Specialty Consultations) ----
    if (ctx.panel == SimPanel::Communicate) {
        int pick = -1;
        handle_list(static_cast<int>(kConsultCount), 74, 33, 4, pick);
        if (pick >= 0) {
            sim::call_consult(bp, ctx.sim, kConsultSpecialties[static_cast<size_t>(pick)]);
            ctx.top_view = TopViewMode::Chart;
            audio::play_confirm(ctx.config.sound_enabled);
        }
        return;
    }

    // ---- PANEL 7: DEVİR (Disposition + Final Diagnosis -> Debrief!) ----
    if (ctx.panel == SimPanel::Handoff) {
        if (in.repeat & KEY_DUP)   { if (ctx.handoff_row > 0) --ctx.handoff_row; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.repeat & KEY_DDOWN) { if (ctx.handoff_row < 2) ++ctx.handoff_row; audio::play_tick(ctx.config.sound_enabled); return; }

        int dir = (in.down & KEY_DRIGHT) ? 1 : ((in.down & KEY_DLEFT) ? -1 : 0);
        if (dir != 0) {
            audio::play_tick(ctx.config.sound_enabled);
            if (ctx.handoff_row == 0) {
                ctx.sim.selected_dispo = (ctx.sim.selected_dispo + dir + kDispositionCount) % kDispositionCount;
            } else if (ctx.handoff_row == 1 && !ctx.sim.differentials.empty()) {
                int n = static_cast<int>(ctx.sim.differentials.size());
                ctx.sim.selected_dx_idx = (ctx.sim.selected_dx_idx + dir + n) % n;
            }
            return;
        }
        if (in.down & KEY_A) {
            if (ctx.handoff_row == 0) ctx.sim.selected_dispo = (ctx.sim.selected_dispo + 1) % kDispositionCount;
            else if (ctx.handoff_row == 1 && !ctx.sim.differentials.empty()) ctx.sim.selected_dx_idx = (ctx.sim.selected_dx_idx + 1) % static_cast<int>(ctx.sim.differentials.size());
            else trigger_handoff_finish(ctx);
            return;
        }
        if (in.touch_up) {
            if (Rect{8, 82, 304, 34}.contains(in.last_tx, in.last_ty)) {
                ctx.handoff_row = 0; ctx.sim.selected_dispo = (ctx.sim.selected_dispo + 1) % kDispositionCount; audio::play_tick(ctx.config.sound_enabled); return;
            }
            if (Rect{8, 124, 304, 34}.contains(in.last_tx, in.last_ty)) {
                ctx.handoff_row = 1;
                if (!ctx.sim.differentials.empty()) ctx.sim.selected_dx_idx = (ctx.sim.selected_dx_idx + 1) % static_cast<int>(ctx.sim.differentials.size());
                else switch_panel(ctx, SimPanel::Differential);
                audio::play_tick(ctx.config.sound_enabled); return;
            }
            if (Rect{28, 168, 264, 34}.contains(in.last_tx, in.last_ty)) {
                trigger_handoff_finish(ctx); return;
            }
        }
    }
}

void render_sim_room_bottom(const UiContext& ctx, const ThemeTokens& t) {
    Color ink = theme::ink_on_accent(t.mode);
    const auto& bp = ctx.active_case();

    // 1. TRIAGE INTRO SCREEN (Full Code EMS + Triage Nurse Card!)
    if (ctx.sim.in_triage_intro) {
        ui::draw_card(8, 30, 64, 20, t.border, t.surface, t.bg);
        font::draw_line("← Geri", 40.0f, 34.0f, 0.50f, true, t.text_primary, font::Align::Center, 58.0f);
        font::draw_line(bp.title.c_str(), 194.0f, 34.0f, 0.54f, true, t.accent, font::Align::Center, 224.0f);

        ui::draw_card(10, 56, 300, 44, t.border, t.surface, t.bg);
        font::draw_line("112 / EMS RAPORU", 18.0f, 61.0f, 0.44f, true, t.text_muted, font::Align::Left, 284.0f);
        font::draw_wrapped(bp.ems_report.c_str(), 18.0f, 74.0f, 284.0f, 72.0f, 98.0f, 0.48f, false, t.text_primary);

        ui::draw_card(10, 106, 300, 60, t.warn, t.surface, t.bg);
        font::draw_line("TRİYAJ HEMŞİRESİ NOTU", 18.0f, 111.0f, 0.44f, true, t.warn, font::Align::Left, 284.0f);
        font::draw_wrapped(bp.triage_note.c_str(), 18.0f, 124.0f, 284.0f, 122.0f, 164.0f, 0.48f, false, t.text_primary);

        ui::draw_card(40, 174, 240, 34, t.accent, t.accent, t.bg);
        draw_focus_ring(40, 174, 240, 34, t.warn);
        font::draw_line("Odaya Gir & Başlat (A)", 160.0f, 184.0f, 0.62f, true, ink, font::Align::Center, 228.0f);
        return;
    }

    // 2. DEBRIEFING REPORT (Bottom Detail Tabs)
    if (ctx.sim.finished) {
        const auto& db = ctx.sim.debrief;
        bool t0 = (ctx.debrief_tab == 0);
        ui::draw_card(8,   30, 148, 20, t0 ? t.accent : t.border, t0 ? t.accent : t.surface, t.bg);
        ui::draw_card(164, 30, 148, 20, !t0 ? t.accent : t.border, !t0 ? t.accent : t.surface, t.bg);
        font::draw_line("Kritik Hamleler",  82.0f, 34.0f, 0.52f, t0,  t0 ? ink : t.text_secondary, font::Align::Center, 140.0f);
        font::draw_line("Güvenlik & Ders", 238.0f, 34.0f, 0.52f, !t0, !t0 ? ink : t.text_secondary, font::Align::Center, 140.0f);

        ui::draw_card(8, 54, 304, 144, t.border, t.surface, t.bg);
        if (t0) {
            float y = 60.0f;
            for (const auto& s : db.done_criticals) {
                if (y > 184.0f) break;
                font::draw_line(("✓ " + s).c_str(), 16.0f, y, 0.48f, true, t.ok, font::Align::Left, 288.0f);
                y += 18.0f;
            }
            for (const auto& s : db.missed_criticals) {
                if (y > 184.0f) break;
                font::draw_line(("✕ Kaçırıldı: " + s).c_str(), 16.0f, y, 0.48f, true, t.danger, font::Align::Left, 288.0f);
                y += 18.0f;
            }
        } else {
            float y = 60.0f;
            if (!db.harmful_actions.empty()) {
                font::draw_line("ZARARLI MÜDAHALE UYARISI:", 16.0f, y, 0.46f, true, t.danger, font::Align::Left, 288.0f);
                y += 14.0f;
                y += font::draw_wrapped(db.harmful_actions[0].c_str(), 16.0f, y, 288.0f, y - 2.0f, 120.0f, 0.45f, false, t.danger) + 4.0f;
            }
            font::draw_line("3 ALTIN KLİNİK DERS:", 16.0f, y, 0.46f, true, t.accent, font::Align::Left, 288.0f);
            y += 15.0f;
            for (int i = 0; i < 3 && y < 186.0f; ++i) {
                y += font::draw_wrapped(bp.teaching_points[i].c_str(), 16.0f, y, 288.0f, y - 2.0f, 194.0f, 0.44f, false, t.text_primary) + 3.0f;
            }
        }
        ui::draw_card(12,  204, 142, 28, t.accent, t.accent, t.bg);
        font::draw_line("Tekrar Oyna (A)", 83.0f, 211.0f, 0.56f, true, ink, font::Align::Center, 134.0f);
        ui::draw_card(166, 204, 142, 28, t.border, t.surface, t.bg);
        font::draw_line("Kütüphane (B)", 237.0f, 211.0f, 0.56f, false, t.text_secondary, font::Align::Center, 134.0f);
        return;
    }

    // 3. 2x4 FULL CODE PANEL BAR (y=28..68)
    for (int i = 0; i < kSimPanelCount; ++i) {
        int tx = 6 + (i % 4) * 78;
        int ty = 28 + (i / 4) * 20;
        bool act = (static_cast<int>(ctx.panel) == i);
        ui::draw_card(tx, ty, 75, 18, act ? t.accent : t.border, act ? t.accent : t.surface, t.bg);
        font::draw_line(sim_panel_short(static_cast<SimPanel>(i)), static_cast<float>(tx + 37), static_cast<float>(ty + 3),
                        0.48f, act, act ? ink : t.text_secondary, font::Align::Center, 71.0f);
    }

    // Bottom Open-World Free Command Bar (y=212..236)
    const char* ow_lbl = "X: Serbest AI Komut (Açık Dünya)";
    if (ctx.panel == SimPanel::Patient)          ow_lbl = "X: Hastaya Serbest Soru Sor (AI)";
    else if (ctx.panel == SimPanel::Exam)        ow_lbl = "X: Özel Muayene Yaz (AI)";
    else if (ctx.panel == SimPanel::Differential)ow_lbl = "X: Serbest Ayırıcı Tanı Ekle";
    else if (ctx.panel == SimPanel::Investigate) ow_lbl = "X: Nadir Tetkik İste (AI)";
    else if (ctx.panel == SimPanel::Intervene)   ow_lbl = "X: Serbest İlaç / Doz Emri (AI)";
    else if (ctx.panel == SimPanel::Communicate) ow_lbl = "X: Konsültan / Aile İletişimi (AI)";
    ui::draw_card(8, 212, 224, 24, t.ok, blend_color(t.surface, t.ok, 28), t.bg);
    font::draw_line(ow_lbl, 120.0f, 218.0f, 0.48f, true, t.ok, font::Align::Center, 216.0f);
    ui::draw_card(238, 212, 74, 24, t.border, t.surface, t.bg);
    font::draw_line("Çıkış", 275.0f, 218.0f, 0.50f, false, t.text_secondary, font::Align::Center, 68.0f);

    // ---- PANEL 0: HASTA ----
    if (ctx.panel == SimPanel::Patient) {
        static constexpr const char* kQ[6] = {
            "1. Şikayet & OPQRST (HPI) Sor", "2. Özgeçmiş & Hastalıklar (PMH)",
            "3. Kullandığı İlaçları Sor",    "4. Alerji & Sosyal Öykü",
            "5. Uzman Hekim (Attending) İpucu", "6. Triyaj Hemşiresi Özeti"
        };
        for (int v = 0; v < 4; ++v) {
            int idx = ctx.panel_scroll + v;
            if (idx >= 6) break;
            int y = 74 + v * 33;
            bool sel = (idx == ctx.panel_cursor);
            ui::draw_card(8, y, 304, 30, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
            if (sel) draw_focus_ring(8, y, 304, 30, t.warn);
            font::draw_line(kQ[idx], 16.0f, static_cast<float>(y + 8), 0.54f, sel, idx == 4 ? t.warn : t.text_primary, font::Align::Left, 288.0f);
        }
        return;
    }

    // ---- PANEL 1: MUAYENE (11 Systems) ----
    if (ctx.panel == SimPanel::Exam) {
        for (int v = 0; v < 4; ++v) {
            int idx = ctx.panel_scroll + v;
            if (idx >= kExamSystemCount) break;
            int y = 74 + v * 33;
            bool sel  = (idx == ctx.panel_cursor);
            bool done = ctx.sim.exam_done[static_cast<size_t>(idx)];
            ui::draw_card(8, y, 304, 30, sel ? t.accent : (done ? t.ok : t.border), sel ? t.surface_alt : t.surface, t.bg);
            if (sel) draw_focus_ring(8, y, 304, 30, t.warn);
            ui::draw_card(14, y + 6, 44, 18, done ? t.ok : t.accent, t.bg, sel ? t.surface_alt : t.surface);
            font::draw_line(exam_system_code(idx), 36.0f, static_cast<float>(y + 8), 0.44f, true, done ? t.ok : t.accent, font::Align::Center, 40.0f);
            font::draw_line(exam_system_name(idx), 64.0f, static_cast<float>(y + 8), 0.52f, sel, t.text_primary, font::Align::Left, 212.0f);
            font::draw_line(done ? "✓" : "Yap", 304.0f, static_cast<float>(y + 8), 0.50f, true, done ? t.ok : t.text_muted, font::Align::Right, 28.0f);
        }
        return;
    }

    // ---- PANEL 2: STABİLİZE (12 ABCs) ----
    if (ctx.panel == SimPanel::Stabilize) {
        for (int v = 0; v < 4; ++v) {
            int idx = ctx.panel_scroll + v;
            if (idx >= static_cast<int>(kStabilizeCount)) break;
            const auto& it = kStabilizeActions[static_cast<size_t>(idx)];
            int y = 74 + v * 33;
            bool sel = (idx == ctx.panel_cursor);
            ui::draw_card(8, y, 304, 30, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
            if (sel) draw_focus_ring(8, y, 304, 30, t.warn);
            font::draw_line(it.label, 16.0f, static_cast<float>(y + 3),  0.54f, sel, t.text_primary, font::Align::Left, 286.0f);
            font::draw_line(it.sub,   16.0f, static_cast<float>(y + 17), 0.43f, false, t.text_muted, font::Align::Left, 286.0f);
        }
        return;
    }

    // ---- PANEL 3: AYIRICI TANI ----
    if (ctx.panel == SimPanel::Differential) {
        int cnt = static_cast<int>(bp.differential_pool.size());
        for (int v = 0; v < 4; ++v) {
            int idx = ctx.panel_scroll + v;
            if (idx >= cnt) break;
            const std::string& dx = bp.differential_pool[static_cast<size_t>(idx)];
            bool chk = (std::find(ctx.sim.differentials.begin(), ctx.sim.differentials.end(), dx) != ctx.sim.differentials.end());
            int y = 74 + v * 33;
            bool sel = (idx == ctx.panel_cursor);
            ui::draw_card(8, y, 304, 30, sel ? t.accent : (chk ? t.ok : t.border),
                          sel ? t.surface_alt : (chk ? blend_color(t.surface, t.ok, 28) : t.surface), t.bg);
            if (sel) draw_focus_ring(8, y, 304, 30, t.warn);
            ui::draw_card(14, y + 8, 14, 14, chk ? t.ok : t.border_strong, chk ? t.ok : t.bg, t.surface);
            if (chk) font::draw_line("✓", 21.0f, static_cast<float>(y + 8), 0.48f, true, ink, font::Align::Center, 12.0f);
            font::draw_line(dx.c_str(), 34.0f, static_cast<float>(y + 8), 0.52f, sel || chk, t.text_primary, font::Align::Left, 270.0f);
        }
        return;
    }

    // ---- PANEL 4: TETKİK ----
    if (ctx.panel == SimPanel::Investigate) {
        static constexpr const char* kF[4] = {"Tümü", "Yatakbaşı", "Lab", "Görüntü"};
        for (int f = 0; f < 4; ++f) {
            bool act = (ctx.inv_filter == f);
            int fx = 8 + f * 76;
            ui::draw_card(fx, 72, 74, 18, act ? t.accent : t.border, act ? t.accent_subtle : t.surface, t.bg);
            font::draw_line(kF[f], static_cast<float>(fx + 37), 75.0f, 0.46f, act, act ? t.accent : t.text_secondary, font::Align::Center, 70.0f);
        }
        auto list = filtered_invs(ctx.inv_filter);
        for (int v = 0; v < 3; ++v) {
            int idx = ctx.panel_scroll + v;
            if (idx >= static_cast<int>(list.size())) break;
            const auto& inv = kInvestigations[list[static_cast<size_t>(idx)]];
            int y = 94 + v * 38;
            bool sel = (idx == ctx.panel_cursor);
            bool ord = false;
            for (const auto& o : ctx.sim.orders) if (o.id == inv.id) ord = true;
            ui::draw_card(8, y, 304, 35, sel ? t.accent : (ord ? t.ok : t.border), sel ? t.surface_alt : t.surface, t.bg);
            if (sel) draw_focus_ring(8, y, 304, 35, t.warn);
            font::draw_line(inv.label, 16.0f, static_cast<float>(y + 4), 0.54f, sel, t.text_primary, font::Align::Left, 224.0f);
            char dl[32];
            std::snprintf(dl, sizeof(dl), "%s · %s", inv.group, inv.delay_min == 0 ? "Anında" : "Gecikmeli");
            font::draw_line(dl, 16.0f, static_cast<float>(y + 20), 0.44f, false, t.text_muted, font::Align::Left, 224.0f);
            font::draw_line(ord ? "İstendi ✓" : "İste (A)", 304.0f, static_cast<float>(y + 10), 0.48f, true, ord ? t.ok : t.accent, font::Align::Right, 66.0f);
        }
        return;
    }

    // ---- PANEL 5: MÜDAHALE (12 Categories!) ----
    if (ctx.panel == SimPanel::Intervene) {
        ui::draw_card(8, 72, 304, 18, t.accent, t.accent_subtle, t.bg);
        char ch[48];
        std::snprintf(ch, sizeof(ch), "← %d/12: %s →", static_cast<int>(ctx.interv_cat) + 1, interv_cat_name(ctx.interv_cat));
        font::draw_line(ch, 160.0f, 75.0f, 0.50f, true, t.accent, font::Align::Center, 294.0f);

        auto list = filtered_intervs(ctx.interv_cat);
        for (int v = 0; v < 3; ++v) {
            int idx = ctx.panel_scroll + v;
            if (idx >= static_cast<int>(list.size())) break;
            const auto& iv = kInterventions[list[static_cast<size_t>(idx)]];
            int y = 94 + v * 38;
            bool sel = (idx == ctx.panel_cursor);
            ui::draw_card(8, y, 304, 35, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
            if (sel) draw_focus_ring(8, y, 304, 35, t.warn);
            font::draw_line(iv.label,    16.0f, static_cast<float>(y + 4),  0.54f, sel, t.text_primary, font::Align::Left, 286.0f);
            font::draw_line(iv.dose_sub, 16.0f, static_cast<float>(y + 19), 0.43f, false, t.text_muted, font::Align::Left, 286.0f);
        }
        return;
    }

    // ---- PANEL 6: İLETİŞİM (12 Specialty Consultations) ----
    if (ctx.panel == SimPanel::Communicate) {
        for (int v = 0; v < 4; ++v) {
            int idx = ctx.panel_scroll + v;
            if (idx >= static_cast<int>(kConsultCount)) break;
            const char* sp = kConsultSpecialties[static_cast<size_t>(idx)];
            bool called = (std::find(ctx.sim.consults_called.begin(), ctx.sim.consults_called.end(), std::string(sp)) != ctx.sim.consults_called.end());
            int y = 74 + v * 33;
            bool sel = (idx == ctx.panel_cursor);
            ui::draw_card(8, y, 304, 30, sel ? t.accent : (called ? t.ok : t.border), sel ? t.surface_alt : t.surface, t.bg);
            if (sel) draw_focus_ring(8, y, 304, 30, t.warn);
            font::draw_line(sp, 16.0f, static_cast<float>(y + 8), 0.52f, sel, t.text_primary, font::Align::Left, 224.0f);
            font::draw_line(called ? "Arandı ✓" : "Ara (A)", 304.0f, static_cast<float>(y + 8), 0.48f, true, called ? t.ok : t.accent, font::Align::Right, 66.0f);
        }
        return;
    }

    // ---- PANEL 7: DEVİR (Disposition + Final Dx + HAND-OFF!) ----
    ui::draw_card(8, 82, 304, 34, ctx.handoff_row == 0 ? t.accent : t.border, ctx.handoff_row == 0 ? t.surface_alt : t.surface, t.bg);
    if (ctx.handoff_row == 0) draw_focus_ring(8, 82, 304, 34, t.warn);
    font::draw_line("1. DİSPOZİSYON (←/→)", 16.0f, 86.0f, 0.44f, true, t.text_muted, font::Align::Left, 286.0f);
    font::draw_line(disposition_name_tr(ctx.sim.selected_dispo), 16.0f, 99.0f, 0.54f, true, t.accent, font::Align::Left, 286.0f);

    ui::draw_card(8, 124, 304, 34, ctx.handoff_row == 1 ? t.accent : t.border, ctx.handoff_row == 1 ? t.surface_alt : t.surface, t.bg);
    if (ctx.handoff_row == 1) draw_focus_ring(8, 124, 304, 34, t.warn);
    font::draw_line("2. KESİN TANI (Ayırıcı Listeden ←/→)", 16.0f, 128.0f, 0.44f, true, t.text_muted, font::Align::Left, 286.0f);
    const char* fdx = ctx.sim.differentials.empty()
        ? "Önce [Ayırıcı] sekmesinden tanı seç!"
        : ctx.sim.differentials[static_cast<size_t>(std::clamp(ctx.sim.selected_dx_idx, 0, static_cast<int>(ctx.sim.differentials.size()) - 1))].c_str();
    font::draw_line(fdx, 16.0f, 141.0f, 0.52f, true, ctx.sim.differentials.empty() ? t.warn : t.ok, font::Align::Left, 286.0f);

    ui::draw_card(28, 168, 264, 34, t.danger, t.danger, t.bg);
    if (ctx.handoff_row == 2) draw_focus_ring(28, 168, 264, 34, t.warn);
    font::draw_line("HASTAYI DEVRET & KARNE AL (A)", 160.0f, 178.0f, 0.58f, true, Color::hex(0xFFFFFF), font::Align::Center, 254.0f);
}

} // namespace app_ui
} // namespace medsim3ds
