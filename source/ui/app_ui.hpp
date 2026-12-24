#pragma once

#include "../audio/audio.hpp"
#include "../core/action_catalog.hpp"
#include "../core/ai_prompts.hpp"
#include "../core/builtin_cases.hpp"
#include "../core/sim_engine.hpp"
#include "../core/sim_models.hpp"
#include "../core/utf8_sanitize.hpp"
#include "../core/waveform_engine.hpp"
#include "../input/input.hpp"
#include "../net/gemini_client.hpp"
#include "../storage/case_store.hpp"
#include "font.hpp"
#include "primitives.hpp"
#include "theme.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace medsim3ds {

enum class AppScreen : uint8_t {
    Library     = 0, // Built-in 12 + Unlimited Permanent AI Cases
    CaseFactory = 1, // AI Case Generator Studio
    SimRoom     = 2  // Live Full Code Resuscitation Room + Debrief
};

enum class TopViewMode : uint8_t {
    Monitor = 0, // Live ECG + Pleth + Vitals + Latest Chart
    Ecg12   = 1, // Full 4x3 12-Lead Live ECG
    Results = 2, // Delivered & Pending Lab/Imaging Results
    ExamVis = 3, // Live 9-Quad Abdomen & Dual-Eye Pupil Visual
    Chart   = 4  // Timestamped Clinical Log
};
inline constexpr int kTopViewCount = 5;

inline const char* top_view_name(TopViewMode m) noexcept {
    static constexpr const char* kN[kTopViewCount] = {"Monitör", "12-Der EKG", "Sonuçlar", "Muayene", "Chart"};
    return kN[static_cast<uint8_t>(m) % kTopViewCount];
}

// 8 Full Code Panels on Bottom Screen during SimRoom!
enum class SimPanel : uint8_t {
    Patient       = 0, // Hasta (Demographics + AI Chat + Attending/Nurse)
    Exam          = 1, // Muayene (11 Systems + ndsp Heart/Lung + Custom AI Exam)
    Stabilize     = 2, // Stabilize (12 ABCs)
    Differential  = 3, // Ayırıcı (Differential List + Custom)
    Investigate   = 4, // Tetkik (24 Tests + Custom Rare AI Test)
    Intervene     = 5, // Müdahale (12 Categories, 54 Orders + Custom AI Order)
    Communicate   = 6, // İletişim (12 Consults + Custom AI Dialogue)
    Handoff       = 7  // Devir (6 Dispositions + Final Dx -> Debrief!)
};
inline constexpr int kSimPanelCount = 8;

inline const char* sim_panel_short(SimPanel p) noexcept {
    static constexpr const char* kN[kSimPanelCount] = {
        "Hasta", "Muayene", "Stabilize", "Ayırıcı",
        "Tetkik", "Müdahale", "İletişim", "Devir"
    };
    return kN[static_cast<uint8_t>(p) % kSimPanelCount];
}

enum class UiModal : uint8_t {
    None         = 0,
    Settings     = 1,
    ControlsHelp = 2
};

struct UiContext {
    AppConfig   config{};
    UserStats   stats{};
    InputState  input{};
    std::string storage_root = storage::kDefaultRoot;
    std::string api_key;

    bool        should_exit   = false;
    bool        ptmu_ready    = false;
    bool        dirty_save    = false;
    uint32_t    frame_tick    = 0;
    uint8_t     battery_level = 5;
    bool        charging      = false;
    int         clock_hour    = 12;
    int         clock_min     = 0;
    double      sim_time      = 0.0;

    // Master Case Library (12 built-in + unlimited permanent SD AI cases!)
    std::vector<CaseBlueprint> cases;
    int         lib_filter    = 0; // 0=Tümü, 1=Yerleşik(12), 2=AI Vakaları
    int         lib_cursor    = 0;
    int         lib_scroll    = 0;
    bool        lib_bar_focus = false;

    // AI Case Factory State
    Specialty   gen_spec      = Specialty::Emergency;
    Difficulty  gen_diff      = Difficulty::Intern;
    std::string gen_custom_topic;
    int         gen_cursor    = 0; // 0=Branş, 1=Zorluk, 2=Özel Konu, 3=Üret & Kaydet!
    std::string gen_status;

    // Active Simulation Room State
    AppScreen    screen         = AppScreen::Library;
    size_t       active_case_i  = 0;
    LiveSimState sim{};
    TopViewMode  top_view       = TopViewMode::Monitor;
    int          top_scroll     = 0;

    SimPanel     panel          = SimPanel::Patient;
    bool         panel_bar_foc  = false;
    int          panel_cursor   = 0;
    int          panel_scroll   = 0;
    int          inv_filter     = 0; // 0=Tümü, 1=Yatakbaşı, 2=Lab, 3=Görüntü
    IntervCat    interv_cat     = IntervCat::Procedures;
    int          handoff_row    = 0; // 0=Dispo, 1=Final Dx, 2=DEVİR ET!
    int          debrief_tab    = 0; // 0=Kritik, 1=Güvenlik/Dersler

    // Modal & Status
    UiModal      modal          = UiModal::None;
    int          modal_cursor   = 0;
    std::string  ping_status;
    std::string  toast_msg;
    uint32_t     toast_frames   = 0;

    void show_toast(const std::string& msg) {
        toast_msg    = msg;
        toast_frames = 120;
    }

    const CaseBlueprint& active_case() const noexcept {
        return cases[active_case_i < cases.size() ? active_case_i : 0u];
    }

    std::vector<size_t> filtered_cases() const {
        std::vector<size_t> out;
        for (size_t i = 0; i < cases.size(); ++i) {
            if (lib_filter == 1 && cases[i].is_ai_generated) continue;
            if (lib_filter == 2 && !cases[i].is_ai_generated) continue;
            out.push_back(i);
        }
        return out;
    }

    bool has_api_key() const noexcept { return api_key.size() >= 10; }
};

namespace app_ui {

inline Color urgency_color(Urgency u, const ThemeTokens& t) noexcept {
    if (u == Urgency::Critical) return t.danger;
    if (u == Urgency::Caution)  return t.warn;
    return t.ok;
}

inline void draw_focus_ring(int x, int y, int w, int h, Color c) {
    ui::hline(x - 1, y - 1, w + 2, c);
    ui::hline(x - 1, y + h, w + 2, c);
    ui::vline(x - 1, y - 1, h + 2, c);
    ui::vline(x + w, y - 1, h + 2, c);
}

void init(UiContext& ctx, const std::string& root_dir);
void shutdown(UiContext& ctx);
void on_suspend(UiContext& ctx);
void update(UiContext& ctx);
void render_top(const UiContext& ctx, int stereo_px = 0);
void render_bottom(const UiContext& ctx);

void persist_if_dirty(UiContext& ctx);
void reload_case_library(UiContext& ctx);
void launch_case(UiContext& ctx, size_t case_idx);
void send_open_world_prompt(UiContext& ctx, const std::string& ctx_tag, const std::string& hint_tr);

void update_sim_room(UiContext& ctx);
void render_sim_room_bottom(const UiContext& ctx, const ThemeTokens& t);

} // namespace app_ui
} // namespace medsim3ds
