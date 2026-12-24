#include "app_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace medsim3ds {
namespace app_ui {

namespace {

void draw_box_border(int x, int y, int w, int h, Color c) {
    ui::hline(x, y, w, c);
    ui::hline(x, y + h - 1, w, c);
    ui::vline(x, y, h, c);
    ui::vline(x + w - 1, y, h, c);
}

void render_top_bar(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kTopWidth, 24, t.surface);
    ui::hline(0, 23, theme::kTopWidth, t.border);

    // Clean stethoscope/AI badge dot + App Name
    ui::fill_circle(11, 12, 4, net::is_busy() ? t.warn : t.accent);
    font::draw_line("MedSim3DS", 20.0f, 5.0f, 0.66f, true, t.text_primary, font::Align::Left, 84.0f);

    if (net::is_busy()) {
        int dots = static_cast<int>((ctx.frame_tick / 16u) % 4u);
        static constexpr const char* kSpin[4] = {"Gemini AI Düşünüyor", "Gemini AI Düşünüyor.", "Gemini AI Düşünüyor..", "Gemini AI Düşünüyor..."};
        font::draw_line(kSpin[dots], 210.0f, 6.0f, 0.50f, true, t.warn, font::Align::Center, 210.0f);
    } else if (ctx.screen == AppScreen::SimRoom && ctx.sim.active) {
        char st[56];
        std::snprintf(st, sizeof(st), "Dk %d · %s · Y: Görünüm (%s)",
                      ctx.sim.elapsed_min,
                      ctx.sim.stabilized ? "Stabil" : "Aktif",
                      top_view_name(ctx.top_view));
        font::draw_line(st, 212.0f, 6.0f, 0.48f, true, ctx.sim.stabilized ? t.ok : t.accent, font::Align::Center, 224.0f);
    } else {
        char st[56];
        std::snprintf(st, sizeof(st), "%s · %zu Vaka",
                      ctx.has_api_key() ? "Gemini API Hazır" : "Çevrimdışı Mod",
                      ctx.cases.size());
        font::draw_line(st, 212.0f, 6.0f, 0.50f, false, ctx.has_api_key() ? t.ok : t.text_secondary, font::Align::Center, 216.0f);
    }

    char clk[10];
    std::snprintf(clk, sizeof(clk), "%02d:%02d", ctx.clock_hour, ctx.clock_min);
    font::draw_line(clk, 392.0f, 5.0f, 0.64f, true, t.text_secondary, font::Align::Right, 42.0f);
    ui::draw_battery(334, 8, ctx.battery_level, ctx.charging, t);
}

void render_library_top(const UiContext& ctx, const ThemeTokens& t) {
    auto list = ctx.filtered_cases();
    if (list.empty()) {
        ui::draw_card(12, 34, 376, 196, t.accent, t.surface, t.bg);
        font::draw_line("Henüz AI Üretimi Vaka Yok!", 200.0f, 96.0f, 0.72f, true, t.accent, font::Align::Center, 350.0f);
        font::draw_line("Alt ekrandan [+ AI Vaka Üret] ile sonsuz kalıcı vaka oluştur!", 200.0f, 126.0f, 0.52f, false, t.text_secondary, font::Align::Center, 350.0f);
        return;
    }
    size_t ci = list[static_cast<size_t>(std::clamp(ctx.lib_cursor, 0, static_cast<int>(list.size()) - 1))];
    const CaseBlueprint& bp = ctx.cases[ci];
    int best = ctx.stats.best_score_for(bp.id);

    ui::draw_card(8, 28, 384, 158, bp.is_ai_generated ? t.ok : t.accent, t.surface, t.bg);
    ui::draw_card(16, 36, 86, 17, bp.is_ai_generated ? t.ok : t.accent,
                  blend_color(t.surface, bp.is_ai_generated ? t.ok : t.accent, 36), t.surface);
    font::draw_line(specialty_name_tr(bp.specialty), 59.0f, 38.0f, 0.46f, true,
                    bp.is_ai_generated ? t.ok : t.accent, font::Align::Center, 82.0f);

    char tag[48];
    std::snprintf(tag, sizeof(tag), "%s · %s · %s",
                  bp.is_ai_generated ? "AI VAKA" : "YERLEŞİK",
                  difficulty_name_tr(bp.difficulty),
                  bp.id.c_str());
    font::draw_line(tag, 382.0f, 38.0f, 0.46f, true, t.text_muted, font::Align::Right, 260.0f);

    font::draw_line(bp.title.c_str(), 16.0f, 58.0f, 0.72f, true, t.text_primary, font::Align::Left, 368.0f);
    char dem[64];
    std::snprintf(dem, sizeof(dem), "%s · %d%s · %d cm · %d kg · %s",
                  bp.patient_name.c_str(), bp.age, bp.sex.c_str(), bp.height_cm, bp.weight_kg, bp.code_status.c_str());
    font::draw_line(dem, 16.0f, 78.0f, 0.48f, true, t.accent, font::Align::Left, 368.0f);
    ui::hline(16, 94, 368, t.border);

    font::draw_line("TRİYAJ NOTU:", 16.0f, 100.0f, 0.44f, true, t.warn, font::Align::Left, 120.0f);
    font::draw_wrapped(bp.triage_note.c_str(), 16.0f, 113.0f, 368.0f, 110.0f, 182.0f, 0.50f, false, t.text_primary);

    ui::draw_card(8, 190, 384, 44, t.border, t.surface, t.bg);
    char st[96];
    if (best >= 0) {
        std::snprintf(st, sizeof(st), "En İyi Skor: %%%d · Toplam Çözülen: %u · AI Vakası: %u",
                      best, static_cast<unsigned>(ctx.stats.cases_completed), static_cast<unsigned>(ctx.stats.ai_cases_created));
    } else {
        std::snprintf(st, sizeof(st), "Henüz çözülmedi · Toplam Çözülen: %u · AI Vakası: %u",
                      static_cast<unsigned>(ctx.stats.cases_completed), static_cast<unsigned>(ctx.stats.ai_cases_created));
    }
    font::draw_line("Full Code + Açık Dünya Gemini Pro Klinik Simülatörü", 16.0f, 195.0f, 0.54f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_line(st, 16.0f, 214.0f, 0.48f, false, t.text_secondary, font::Align::Left, 368.0f);
}

void render_factory_top(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(8, 28, 384, 158, t.accent, t.surface, t.bg);
    font::draw_line("SONSUZ KALICI AI VAKA FABRİKASI", 200.0f, 38.0f, 0.64f, true, t.accent, font::Align::Center, 368.0f);
    ui::hline(20, 58, 360, t.border);

    font::draw_line("Gemini Pro seçtiğin branş, zorluk ve serbest konuya göre:", 20.0f, 66.0f, 0.50f, true, t.text_primary, font::Align::Left, 360.0f);
    font::draw_line("• Tam 11 sistem fizik muayene + 12-Der EKG + ses profili", 24.0f, 86.0f,  0.48f, false, t.text_secondary, font::Align::Left, 356.0f);
    font::draw_line("• Tutarlı lab/kan gazı/görüntüleme + nedensel fizyoloji",   24.0f, 104.0f, 0.48f, false, t.text_secondary, font::Align::Left, 356.0f);
    font::draw_line("• SD karta (cases/ai_XXXX.json) KALICI olarak kaydeder!",   24.0f, 122.0f, 0.48f, true, t.ok,             font::Align::Left, 356.0f);
    font::draw_line("• Üretilen vakalar sonra ÇEVRİMDIŞI bile tekrar oynanır!",  24.0f, 140.0f, 0.48f, false, t.text_secondary, font::Align::Left, 356.0f);

    char cfg[76];
    std::snprintf(cfg, sizeof(cfg), "Model: %s · API Anahtarı: %s",
                  net::choose_model(ctx.config.api_profile, true),
                  ctx.has_api_key() ? "Kayıtlı ✓" : "EKSİK (START->Ayarlar)");
    font::draw_line(cfg, 200.0f, 164.0f, 0.48f, true, ctx.has_api_key() ? t.ok : t.danger, font::Align::Center, 360.0f);

    Color fb = net::is_busy() ? t.warn : t.accent;
    ui::draw_card(8, 190, 384, 44, fb, t.surface, t.bg);
    font::draw_line(net::is_busy() ? "Gemini Pro yeni vaka JSON'unu üretiyor (5-12 sn)..." : "Vaka Üretim Durumu:",
                    16.0f, 195.0f, 0.52f, true, fb, font::Align::Left, 368.0f);
    font::draw_line(ctx.gen_status.empty() ? "Parametreleri seç ve [Üret & Kalıcı Kaydet] butonuna bas!" : ctx.gen_status.c_str(),
                    16.0f, 214.0f, 0.48f, false, t.text_secondary, font::Align::Left, 368.0f);
}

void render_monitor_view(const UiContext& ctx, const ThemeTokens& t) {
    const auto& v  = ctx.sim.vitals;
    const auto& bp = ctx.active_case();
    bool arrest = (v.rhythm == RhythmKind::Vfib || v.rhythm == RhythmKind::Asystole);
    bool danger = arrest || v.sbp < 90 || v.spo2 < 90 || v.gcs <= 8;

    // LEFT: Live 60 FPS ECG Lead II + SpO2 Plethysmogram!
    int mx = 8, my = 28, mw = 252, mh = 114;
    ui::draw_ecg_grid(mx, my, mw, mh, 6, t, GridMode::Major5mm);
    draw_box_border(mx, my, mw, mh, danger ? t.danger : t.border_strong);

    int ecg_y = my + 38;
    int prev_y = ecg_y;
    for (int i = 0; i < mw - 10; ++i) {
        double ts = ctx.sim_time - 2.4 + static_cast<double>(i) / 100.0;
        double mv = wave::sample_ecg_mv(v, 1, ts);
        int ny = std::clamp(ecg_y - static_cast<int>(std::lround(mv * 24.0)), my + 14, my + 70);
        if (i == 0) prev_y = ny;
        ui::draw_trace_step(mx + 5 + i, prev_y, ny, my + 12, my + 72, 2, arrest ? t.danger : t.ecg_trace);
        prev_y = ny;
    }

    int pl_y = my + 104;
    int prev_p = pl_y;
    for (int i = 0; i < mw - 10; ++i) {
        double ts = ctx.sim_time - 2.4 + static_cast<double>(i) / 100.0;
        double pl = wave::sample_pleth(v, ts);
        int ny = std::clamp(pl_y - static_cast<int>(std::lround(pl * 26.0)), my + 74, my + mh - 4);
        if (i == 0) prev_p = ny;
        ui::draw_trace_step(mx + 5 + i, prev_p, ny, my + 73, my + mh - 3, 2, t.ecg_caliper);
        prev_p = ny;
    }

    // HUD chips on top of waveform (never obscured!)
    ui::fill_rect(mx + 4, my + 3, 142, 13, t.surface);
    font::draw_line(rhythm_name_tr(v.rhythm), static_cast<float>(mx + 8), static_cast<float>(my + 4), 0.46f, true, arrest ? t.danger : t.accent, font::Align::Left, 136.0f);
    if (ctx.sim.iv_access || ctx.sim.oxygen_on || ctx.sim.intubated) {
        char eq[32];
        std::snprintf(eq, sizeof(eq), "%s%s%s", ctx.sim.iv_access ? "IV " : "", ctx.sim.oxygen_on ? "O2 " : "", ctx.sim.intubated ? "ETT" : "");
        ui::fill_rect(mx + mw - 70, my + 3, 66, 13, t.surface);
        font::draw_line(eq, static_cast<float>(mx + mw - 6), static_cast<float>(my + 4), 0.46f, true, t.ok, font::Align::Right, 62.0f);
    }

    // RIGHT: Live Bedside Vital Sign Numbers Card
    ui::draw_card(264, 28, 128, 158, danger ? t.danger : t.border_strong, t.surface, t.bg);
    char b_hr[24], b_ta[28], b_mp[24], b_sp[24], b_rr[28], b_gc[28];
    std::snprintf(b_hr, sizeof(b_hr), "HR:  %d /dk", v.hr);
    std::snprintf(b_ta, sizeof(b_ta), "TA:  %d/%d", v.sbp, v.dbp);
    std::snprintf(b_mp, sizeof(b_mp), "MAP: %d mmHg", v.map());
    std::snprintf(b_sp, sizeof(b_sp), "SpO2: %%%d", v.spo2);
    std::snprintf(b_rr, sizeof(b_rr), "SS:%d · %.1f°C", v.rr, static_cast<double>(v.temp_c));
    std::snprintf(b_gc, sizeof(b_gc), "GKS:%d · Glu:%d", v.gcs, v.glucose);

    font::draw_line(b_hr, 272.0f, 34.0f,  0.62f, true, (v.hr > 120 || v.hr < 50) ? t.danger : t.ok, font::Align::Left, 116.0f);
    font::draw_line(b_ta, 272.0f, 56.0f,  0.62f, true, (v.sbp < 90 || v.sbp > 180) ? t.danger : t.text_primary, font::Align::Left, 116.0f);
    font::draw_line(b_mp, 272.0f, 76.0f,  0.50f, true, v.map() < 65 ? t.danger : t.text_secondary, font::Align::Left, 116.0f);
    ui::hline(272, 92, 112, t.border);
    font::draw_line(b_sp, 272.0f, 98.0f,  0.62f, true, v.spo2 < 92 ? t.danger : t.ecg_caliper, font::Align::Left, 116.0f);
    font::draw_line(b_rr, 272.0f, 120.0f, 0.50f, true, v.rr > 24 || v.rr < 10 ? t.warn : t.text_primary, font::Align::Left, 116.0f);
    font::draw_line(b_gc, 272.0f, 138.0f, 0.48f, true, v.gcs <= 12 ? t.danger : t.text_primary, font::Align::Left, 116.0f);

    int pend = 0;
    for (const auto& o : ctx.sim.orders) if (!o.delivered) ++pend;
    char pstr[28];
    std::snprintf(pstr, sizeof(pstr), "Bekleyen Test: %d", pend);
    font::draw_line(pstr, 272.0f, 162.0f, 0.46f, pend > 0, pend > 0 ? t.warn : t.text_muted, font::Align::Left, 116.0f);

    // Across-the-room appearance banner below waves
    ui::draw_card(8, 146, 252, 40, t.border, t.surface, t.bg);
    char phdr[56];
    std::snprintf(phdr, sizeof(phdr), "%s (%d%s) · Durum:", bp.patient_name.c_str(), bp.age, bp.sex.c_str());
    font::draw_line(phdr, 14.0f, 150.0f, 0.46f, true, t.accent, font::Align::Left, 240.0f);
    font::draw_line(ctx.sim.status_banner.c_str(), 14.0f, 166.0f, 0.46f, false, t.text_primary, font::Align::Left, 240.0f);

    // Bottom Live Event / Latest Chart Feed
    if (!ctx.sim.chart.empty()) {
        const auto& last = ctx.sim.chart.back();
        Color uc = urgency_color(last.urgency, t);
        ui::draw_card(8, 190, 384, 44, uc, t.surface, t.bg);
        char lh[40];
        std::snprintf(lh, sizeof(lh), "[Dk %d] %s", last.minute, last.speaker.c_str());
        font::draw_line(lh, 16.0f, 194.0f, 0.48f, true, uc, font::Align::Left, 140.0f);
        font::draw_line("Y: 12-Der / Sonuçlar / Chart", 384.0f, 194.0f, 0.44f, false, t.text_muted, font::Align::Right, 180.0f);
        font::draw_wrapped(last.text.c_str(), 16.0f, 208.0f, 368.0f, 206.0f, 232.0f, 0.46f, false, t.text_primary);
    }
}

void render_12lead_view(const UiContext& ctx, const ThemeTokens& t) {
    const auto& v = ctx.sim.vitals;
    ui::draw_ecg_grid(8, 28, 384, 158, 4, t, GridMode::Major5mm);
    draw_box_border(8, 28, 384, 158, t.border_strong);

    int col_w = 384 / 4, row_h = 158 / 3;
    static constexpr int kOrd[3][4] = {{0, 3, 6, 9}, {1, 4, 7, 10}, {2, 5, 8, 11}};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            int ld = kOrd[r][c];
            int cx = 8 + c * col_w, cy = 28 + r * row_h;
            if (c > 0) ui::vline(cx, cy + 2, row_h - 4, t.border);
            if (r > 0) ui::hline(cx + 2, cy, col_w - 4, t.border);
            int by = cy + (row_h * 58) / 100;
            int py = by;
            for (int i = 0; i < col_w - 6; ++i) {
                double mv = wave::sample_ecg_mv(v, ld, ctx.sim_time - 1.5 + i / 58.0);
                int ny = std::clamp(by - static_cast<int>(std::lround(mv * 15.0)), cy + 4, cy + row_h - 4);
                if (i == 0) py = ny;
                ui::draw_trace_step(cx + 3 + i, py, ny, cy + 3, cy + row_h - 3, 1, t.ecg_trace);
                py = ny;
            }
            ui::fill_rect(cx + 2, cy + 1, 24, 11, t.ecg_bg);
            font::draw_line(wave::lead_name(ld), static_cast<float>(cx + 4), static_cast<float>(cy + 2), 0.48f, true, t.accent, font::Align::Left, 24.0f);
        }
    }
    ui::draw_card(8, 190, 384, 44, t.accent, t.surface, t.bg);
    char hd[72];
    std::snprintf(hd, sizeof(hd), "Canlı 12-Derivasyon EKG · Ritim: %s (%d /dk)", rhythm_name_tr(v.rhythm), v.hr);
    font::draw_line(hd, 16.0f, 195.0f, 0.56f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_line("Y tuşu ile Monitör / Sonuçlar / Muayene / Chart görünümlerine geç!", 16.0f, 214.0f, 0.48f, false, t.text_secondary, font::Align::Left, 368.0f);
}

void render_results_view(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(8, 28, 384, 206, t.border, t.surface, t.bg);
    font::draw_line("TETKİK & GÖRÜNTÜLEME SONUÇLARI (Results)", 16.0f, 34.0f, 0.54f, true, t.accent, font::Align::Left, 290.0f);
    font::draw_line("Y: Değiştir", 384.0f, 35.0f, 0.46f, false, t.text_muted, font::Align::Right, 80.0f);
    ui::hline(16, 50, 368, t.border);

    if (ctx.sim.orders.empty()) {
        font::draw_line("Henüz tetkik istenmedi. Alt ekrandan [Tetkik] panelini kullan!", 200.0f, 124.0f, 0.52f, false, t.text_muted, font::Align::Center, 356.0f);
        return;
    }
    int n = static_cast<int>(ctx.sim.orders.size());
    int start = std::max(0, n - 4);
    for (int k = 0; k < 4 && (start + k) < n; ++k) {
        const auto& o = ctx.sim.orders[static_cast<size_t>(start + k)];
        int y = 56 + k * 43;
        Color bc = !o.delivered ? t.warn : (o.abnormal ? t.danger : t.ok);
        ui::draw_card(14, y, 372, 39, bc, t.bg, t.surface);
        font::draw_line(o.label.c_str(), 22.0f, static_cast<float>(y + 4), 0.50f, true, bc, font::Align::Left, 260.0f);
        if (!o.delivered) {
            char wt[28];
            std::snprintf(wt, sizeof(wt), "Bekliyor (~%d dk)", std::max(1, o.ready_at_min - ctx.sim.elapsed_min));
            font::draw_line(wt, 378.0f, static_cast<float>(y + 4), 0.46f, true, t.warn, font::Align::Right, 108.0f);
            font::draw_line("Laboratuvar / Radyoloji çalışıyor...", 22.0f, static_cast<float>(y + 19), 0.46f, false, t.text_muted, font::Align::Left, 354.0f);
        } else {
            font::draw_line(o.abnormal ? "ANORMAL!" : "Normal", 378.0f, static_cast<float>(y + 4), 0.46f, true, bc, font::Align::Right, 80.0f);
            font::draw_line(o.result.c_str(), 22.0f, static_cast<float>(y + 19), 0.46f, false, t.text_primary, font::Align::Left, 354.0f);
        }
    }
}

void render_exam_visual_view(const UiContext& ctx, const ThemeTokens& t) {
    const auto& bp = ctx.active_case();
    ui::draw_card(8, 28, 384, 158, t.border, t.surface, t.bg);

    // Left: 9-Quadrant Abdomen Heat Map
    font::draw_line("9 Kadran Batın Haritası", 104.0f, 34.0f, 0.50f, true, t.accent, font::Align::Center, 180.0f);
    static constexpr const char* kQ[9] = {"RHK", "EPİ", "LHK", "R.Y", "GÖB", "L.Y", "R.İ", "SUP", "L.İ"};
    bool abd_done = ctx.sim.exam_done[4];
    for (int i = 0; i < 9; ++i) {
        int qx = 20 + (i % 3) * 56, qy = 52 + (i / 3) * 42;
        int p = bp.abd_pain[static_cast<size_t>(i)];
        Color bc = t.border_strong, fl = t.bg, tx = t.text_muted;
        if (abd_done) {
            if (p >= 3)      { bc = t.danger; fl = blend_color(t.surface, t.danger, 65); tx = t.danger; }
            else if (p >= 1) { bc = t.warn;   fl = blend_color(t.surface, t.warn, 45);   tx = t.warn; }
            else             { bc = t.ok;     fl = blend_color(t.surface, t.ok, 25);     tx = t.ok; }
        }
        ui::draw_card(qx, qy, 52, 36, bc, fl, t.surface);
        font::draw_line(kQ[i], static_cast<float>(qx + 26), static_cast<float>(qy + 5),  0.44f, true, tx, font::Align::Center, 46.0f);
        font::draw_line(abd_done ? (p >= 3 ? "!!!" : (p >= 1 ? "+" : "OK")) : "?",
                        static_cast<float>(qx + 26), static_cast<float>(qy + 19), 0.44f, true, tx, font::Align::Center, 46.0f);
    }

    // Right: Dual-Eye Pupil Visual
    font::draw_line("Pupiller (Sağ / Sol)", 292.0f, 34.0f, 0.50f, true, t.accent, font::Align::Center, 176.0f);
    bool eye_done = ctx.sim.exam_done[0] || ctx.sim.exam_done[9];
    ui::draw_card(202, 52, 180, 124, t.border_strong, Color::hex(0x161E28), t.surface);
    int r_r = eye_done ? std::clamp(bp.pupil_r_mm * 2 + 2, 4, 18) : 8;
    int r_l = eye_done ? std::clamp(bp.pupil_l_mm * 2 + 2, 4, 18) : 8;
    for (int e = 0; e < 2; ++e) {
        int ex = (e == 0) ? 248 : 336, ey = 104;
        ui::fill_circle(ex, ey, 26, Color::hex(0xF8FAFC));
        ui::fill_circle(ex, ey, 19, Color::hex(0x4A7EA8));
        ui::fill_circle(ex, ey, (e == 0) ? r_r : r_l, Color::hex(0x06080A));
        ui::fill_circle(ex - 5, ey - 5, 3, Color::hex(0xFFFFFF));
    }
    char pm[48];
    if (eye_done) std::snprintf(pm, sizeof(pm), "Sağ %dmm(%s) · Sol %dmm(%s)", bp.pupil_r_mm, bp.pupil_r_rx ? "+" : "-", bp.pupil_l_mm, bp.pupil_l_rx ? "+" : "-");
    else std::snprintf(pm, sizeof(pm), "HEENT veya NÖRO muayenesi yap!");
    font::draw_line(pm, 292.0f, 152.0f, 0.44f, true, Color::hex(0xE8F0F8), font::Align::Center, 172.0f);

    ui::draw_card(8, 190, 384, 44, t.accent, t.surface, t.bg);
    font::draw_line("Görsel Muayene Özeti (Batın & Pupiller)", 16.0f, 195.0f, 0.54f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_line("Kardiyak ve Solunum muayenesinde gerçek ndsp oskültasyon sesi çalar!", 16.0f, 214.0f, 0.48f, false, t.text_secondary, font::Align::Left, 368.0f);
}

void render_chart_view(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(8, 28, 384, 206, t.border, t.surface, t.bg);
    font::draw_line("ZAMAN DAMGALI VAKA GÜNLÜĞÜ (Hasta Chart)", 16.0f, 34.0f, 0.54f, true, t.accent, font::Align::Left, 296.0f);
    font::draw_line("Y: Değiştir", 384.0f, 35.0f, 0.46f, false, t.text_muted, font::Align::Right, 76.0f);
    ui::hline(16, 50, 368, t.border);

    int n = static_cast<int>(ctx.sim.chart.size());
    int start = std::max(0, n - 4);
    for (int k = 0; k < 4 && (start + k) < n; ++k) {
        const auto& ce = ctx.sim.chart[static_cast<size_t>(start + k)];
        int y = 56 + k * 43;
        Color uc = urgency_color(ce.urgency, t);
        ui::draw_card(14, y, 372, 39, uc, t.bg, t.surface);
        char hd[40];
        std::snprintf(hd, sizeof(hd), "[Dk %d] %s", ce.minute, ce.speaker.c_str());
        font::draw_line(hd, 22.0f, static_cast<float>(y + 3), 0.46f, true, uc, font::Align::Left, 356.0f);
        font::draw_wrapped(ce.text.c_str(), 22.0f, static_cast<float>(y + 16), 356.0f, static_cast<float>(y + 15), static_cast<float>(y + 37), 0.44f, false, t.text_primary);
    }
}

void render_debrief_top(const UiContext& ctx, const ThemeTokens& t) {
    const auto& bp = ctx.active_case();
    const auto& db = ctx.sim.debrief;
    Color sc = (db.total_score >= 80) ? t.ok : ((db.total_score >= 55) ? t.warn : t.danger);

    ui::draw_card(8, 28, 384, 158, sc, t.surface, t.bg);
    // Left Score Circle Box
    ui::draw_card(16, 36, 118, 102, sc, t.bg, t.surface);
    font::draw_line("OSCE PUAN", 75.0f, 44.0f, 0.48f, true, t.text_muted, font::Align::Center, 106.0f);
    char sbuf[16];
    std::snprintf(sbuf, sizeof(sbuf), "%%%d", db.total_score);
    font::draw_line(sbuf, 75.0f, 66.0f, 1.35f, true, sc, font::Align::Center, 108.0f);
    font::draw_line(db.patient_survived ? "Hasta Yaşadı ✓" : "Arrest / Kayıp", 75.0f, 116.0f, 0.46f, true, db.patient_survived ? t.ok : t.danger, font::Align::Center, 108.0f);

    // Right 5-Axis Score Bars
    struct Axis { const char* lbl; int val; };
    Axis ax[5] = {
        {"Kritik Hamleler", db.critical_score},
        {"Fizik Muayene",   db.exam_score},
        {"Akılcı Tetkik",   db.workup_score},
        {"Hasta Güvenliği", db.safety_score},
        {"Tanı & Devir",    db.dx_dispo_score}
    };
    for (int i = 0; i < 5; ++i) {
        int y = 40 + i * 20;
        font::draw_line(ax[i].lbl, 144.0f, static_cast<float>(y), 0.46f, true, t.text_primary, font::Align::Left, 104.0f);
        ui::draw_card(252, y + 1, 96, 11, t.border, t.bg, t.surface);
        Color bc = (ax[i].val >= 80) ? t.ok : ((ax[i].val >= 50) ? t.warn : t.danger);
        ui::fill_rect(254, y + 3, std::max(2, (92 * ax[i].val) / 100), 7, bc);
        char pv[12];
        std::snprintf(pv, sizeof(pv), "%%%d", ax[i].val);
        font::draw_line(pv, 384.0f, static_cast<float>(y), 0.46f, true, bc, font::Align::Right, 32.0f);
    }

    ui::hline(16, 144, 368, t.border);
    char dxline[96];
    std::snprintf(dxline, sizeof(dxline), "Kesin Tanı: %s · Doğru Devir: %s",
                  bp.true_diagnosis.c_str(), disposition_name_tr(bp.correct_disposition));
    font::draw_line(dxline, 16.0f, 150.0f, 0.48f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_line(bp.teaching_points[0].c_str(), 16.0f, 167.0f, 0.45f, false, t.text_secondary, font::Align::Left, 368.0f);

    ui::draw_card(8, 190, 384, 44, t.accent, t.surface, t.bg);
    font::draw_line("Klinik Değerlendirme & Geri Bildirim:", 16.0f, 194.0f, 0.48f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_wrapped(db.ai_feedback.c_str(), 16.0f, 208.0f, 368.0f, 206.0f, 232.0f, 0.45f, false, t.text_primary);
}

void render_settings_top(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(8, 28, 384, 158, t.accent, t.surface, t.bg);
    font::draw_line("MedSim3DS v1.0 — Gemini Pro AI Kurulumu", 200.0f, 38.0f, 0.62f, true, t.accent, font::Align::Center, 368.0f);
    ui::hline(20, 58, 360, t.border);
    font::draw_line("1) API Anahtarını Ayarlar'dan 3DS klavyesiyle girebilir VEYA", 20.0f, 66.0f, 0.48f, false, t.text_primary, font::Align::Left, 360.0f);
    font::draw_line("   SD kartta sdmc:/3ds/MedSim3DS/api_key.txt içine yapıştır!", 20.0f, 82.0f, 0.48f, true,  t.ok,           font::Align::Left, 360.0f);
    font::draw_line("2) 3DS Wi-Fi açıkken [Bağlantıyı Test Et] ile doğrula!",      20.0f, 102.0f, 0.48f, false, t.text_primary, font::Align::Left, 360.0f);
    font::draw_line("3) Hibrit mod: Vaka Üretimi 2.5-Pro · Canlı Tur 2.5-Flash!", 20.0f, 120.0f, 0.48f, true,  t.accent,       font::Align::Left, 360.0f);
    font::draw_line("4) 3DS saatin yanlışsa TLS SSL Doğrulama'yı kapatabilirsin.",20.0f, 138.0f, 0.46f, false, t.text_muted,   font::Align::Left, 360.0f);

    char kst[64];
    std::snprintf(kst, sizeof(kst), "Anahtar Durumu: %s · Profil: %s",
                  ctx.has_api_key() ? "KAYITLI ✓" : "GİRİLMEDİ", api_profile_name(ctx.config.api_profile));
    font::draw_line(kst, 200.0f, 162.0f, 0.48f, true, ctx.has_api_key() ? t.ok : t.warn, font::Align::Center, 360.0f);

    ui::draw_card(8, 190, 384, 44, t.border, t.surface, t.bg);
    font::draw_line("API Bağlantı Test Sonucu:", 16.0f, 195.0f, 0.50f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_line(ctx.ping_status.empty() ? "Test etmek için alt ekranda [Bağlantıyı Test Et] seç." : ctx.ping_status.c_str(),
                    16.0f, 214.0f, 0.48f, false, t.text_secondary, font::Align::Left, 368.0f);
}

} // namespace

void render_top(const UiContext& ctx, int stereo_px) {
    ThemeTokens t = theme::make_tokens(ctx.config.theme);
    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);
    ui::fill_rect(0, 0, theme::kTopWidth, theme::kTopHeight, t.bg);

    render_top_bar(ctx, t);

    ui::set_stereo_offset(stereo_px);
    font::set_stereo_offset(stereo_px);

    if (ctx.modal == UiModal::Settings || ctx.modal == UiModal::ControlsHelp) {
        render_settings_top(ctx, t);
    } else if (ctx.screen == AppScreen::Library) {
        render_library_top(ctx, t);
    } else if (ctx.screen == AppScreen::CaseFactory) {
        render_factory_top(ctx, t);
    } else if (ctx.screen == AppScreen::SimRoom) {
        if (ctx.sim.finished) {
            render_debrief_top(ctx, t);
        } else if (ctx.top_view == TopViewMode::Ecg12) {
            render_12lead_view(ctx, t);
        } else if (ctx.top_view == TopViewMode::Results) {
            render_results_view(ctx, t);
        } else if (ctx.top_view == TopViewMode::ExamVis) {
            render_exam_visual_view(ctx, t);
        } else if (ctx.top_view == TopViewMode::Chart) {
            render_chart_view(ctx, t);
        } else {
            render_monitor_view(ctx, t);
        }
    }

    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);
}

} // namespace app_ui
} // namespace medsim3ds
