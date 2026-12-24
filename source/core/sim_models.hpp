#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace medsim3ds {

inline constexpr uint32_t kSchemaVersion = 1;

enum class Urgency : uint8_t {
    Info     = 0,
    Caution  = 1,
    Critical = 2
};

enum class ThemeMode : uint8_t {
    IcuMonitor    = 0,
    PaperPink     = 1,
    ThermalOrange = 2,
    NihonGreen    = 3,
    CathLabCyan   = 4,
    ClinicLight   = 5,
    WarmCream     = 6,
    NightShift    = 7,
    PhilipsNavy   = 8,
    SchillerBlue  = 9,
    SakuraClinic  = 10,
    PureOled      = 11
};
inline constexpr uint8_t kThemeCount = 12;

enum class GridMode : uint8_t {
    Full1mm5mm = 0,
    Major5mm   = 1,
    Plain      = 2
};
inline constexpr uint8_t kGridModeCount = 3;

// AI Model Profile
enum class ApiProfile : uint8_t {
    HybridProFlash = 0, // Case Gen & Debrief: gemini-2.5-pro · Live Turn: gemini-2.5-flash (Fastest + Smartest!)
    FullPro        = 1, // Everything gemini-2.5-pro
    FullFlash      = 2  // Everything gemini-2.5-flash
};
inline constexpr uint8_t kApiProfileCount = 3;

inline const char* api_profile_name(ApiProfile p) noexcept {
    if (p == ApiProfile::FullPro)   return "Tam Pro (2.5-pro)";
    if (p == ApiProfile::FullFlash) return "Tam Flash (2.5-flash)";
    return "Hibrit (Pro + Flash)";
}

// Live ECG Rhythm Kinds (for 60 FPS Monitor + 12-Lead Strip!)
enum class RhythmKind : uint8_t {
    SinusNormal  = 0,
    SinusTachy   = 1,
    SinusBrady   = 2,
    AtrialFib    = 3,
    Svt          = 4,
    Vtach        = 5,
    Vfib         = 6,
    Asystole     = 7,
    StemiAnt     = 8,
    StemiInf     = 9,
    CompleteAvb  = 10,
    HyperK       = 11,
    Pericarditis = 12,
    PeS1Q3T3     = 13
};
inline constexpr int kRhythmKindCount = 14;

inline const char* rhythm_name_tr(RhythmKind r) noexcept {
    static constexpr const char* kN[kRhythmKindCount] = {
        "Normal Sinüs", "Sinüs Taşikardisi", "Sinüs Bradikardisi", "Atriyal Fibrilasyon",
        "SVT (AVNRT)", "Ventriküler Taşikardi", "Ventriküler Fibrilasyon", "Asistoli",
        "Anterior STEMI", "İnferior STEMI", "3. Derece Tam AV Blok", "Hiperkalemi (Sivri T)",
        "Akut Perikardit", "Sinüs Taş. + S1Q3T3"
    };
    return kN[static_cast<uint8_t>(r) % kRhythmKindCount];
}

enum class HeartSoundKind : uint8_t {
    Normal = 0,
    S3Gallop,
    AorticStenosis,
    MitralRegurg,
    PericardialRub,
    MuffledTamponade
};

enum class LungSoundKind : uint8_t {
    NormalVesicular = 0,
    FineCrackles,
    CoarseCrackles,
    ExpWheezing,
    InspStridor,
    LeftAbsentPnx
};

enum class Specialty : uint8_t {
    Emergency  = 0,
    Cardiology = 1,
    Trauma     = 2,
    Neurology  = 3,
    Toxicology = 4,
    Internal   = 5,
    Pediatrics = 6,
    ObGynSurg  = 7
};
inline constexpr int kSpecialtyCount = 8;

inline const char* specialty_name_tr(Specialty s) noexcept {
    static constexpr const char* kN[kSpecialtyCount] = {
        "Acil Tıp", "Kardiyoloji", "Travma", "Nöroloji",
        "Toksikoloji", "Dahiliye", "Pediatri", "K.Doğum/Cerr."
    };
    return kN[static_cast<uint8_t>(s) % kSpecialtyCount];
}

enum class Difficulty : uint8_t {
    Student   = 0, // Stajyer (AI hints available)
    Intern    = 1, // İntörn (Standard)
    Attending = 2  // Uzman / Nöbet (Faster deterioration, no hints)
};
inline constexpr int kDifficultyCount = 3;

inline const char* difficulty_name_tr(Difficulty d) noexcept {
    static constexpr const char* kN[kDifficultyCount] = {"Stajyer", "İntörn", "Uzman"};
    return kN[static_cast<uint8_t>(d) % kDifficultyCount];
}

// 11 Full Code Physical Exam Systems
inline constexpr int kExamSystemCount = 11;
inline const char* exam_system_code(int idx) noexcept {
    static constexpr const char* kC[kExamSystemCount] = {
        "HEENT", "BOYUN", "KARD", "SOLUN", "BATIN", "GÜS", "SIRT", "KİS", "CİLT", "NÖRO", "PSİK"
    };
    return kC[((idx % kExamSystemCount) + kExamSystemCount) % kExamSystemCount];
}
inline const char* exam_system_name(int idx) noexcept {
    static constexpr const char* kN[kExamSystemCount] = {
        "Baş-Göz-KBB (HEENT)", "Boyun (Trakea / JVP)", "Kardiyovasküler (Sesli)",
        "Solunum (Sesli)", "Batın (9 Kadran)", "Genitoüriner (GÜS)",
        "Sırt & Yan (CVA / Log-Roll)", "Kas-İskelet & Nabızlar", "Cilt & Perfüzyon",
        "Nöroloji (GKS / CN / Motor)", "Psikiyatrik / MSE"
    };
    return kN[((idx % kExamSystemCount) + kExamSystemCount) % kExamSystemCount];
}

// 6 Full Code Dispositions
inline constexpr int kDispositionCount = 6;
inline const char* disposition_name_tr(int idx) noexcept {
    static constexpr const char* kD[kDispositionCount] = {
        "Yoğun Bakım Yatışı (YBÜ)",
        "Servis Yatışı",
        "Acil Ameliyathane (OR)",
        "Anjiyo / Kateter Laboratuvarı",
        "Acil Gözlem & Takip",
        "Taburcu + Kırmızı Bayrak Eğitimi"
    };
    return kD[((idx % kDispositionCount) + kDispositionCount) % kDispositionCount];
}

struct VitalSigns {
    int   hr       = 82;
    int   sbp      = 120;
    int   dbp      = 76;
    int   spo2     = 98;
    int   rr       = 16;
    float temp_c   = 36.8f;
    int   gcs      = 15;
    int   glucose  = 98;
    RhythmKind rhythm = RhythmKind::SinusNormal;

    int map() const noexcept { return dbp + (sbp - dbp) / 3; }

    void clamp_physiological() noexcept {
        if (rhythm == RhythmKind::Vfib || rhythm == RhythmKind::Asystole) {
            hr = (rhythm == RhythmKind::Asystole) ? 0 : 220;
            sbp = 0; dbp = 0; spo2 = std::min(spo2, 65); rr = 0; gcs = 3;
            return;
        }
        hr      = std::clamp(hr, 22, 230);
        sbp     = std::clamp(sbp, 42, 245);
        dbp     = std::clamp(dbp, 24, std::min(150, sbp - 10));
        spo2    = std::clamp(spo2, 55, 100);
        rr      = std::clamp(rr, 4, 48);
        temp_c  = std::clamp(temp_c, 28.0f, 42.5f);
        gcs     = std::clamp(gcs, 3, 15);
        glucose = std::clamp(glucose, 22, 850);
    }
};

// Causal Physiological Rule inside a CaseBlueprint (deterministic & AI-generatable!)
struct CausalRule {
    std::string trigger_id;   // Action ID or keyword (e.g. "med_nitro", "med_adren_im", "proc_needle")
    std::string message;      // Clinical response printed in chart
    int         d_hr   = 0;
    int         d_sbp  = 0;
    int         d_dbp  = 0;
    int         d_spo2 = 0;
    int         d_rr   = 0;
    int         d_gcs  = 0;
    int         new_rhythm = -1; // -1 = unchanged, 0..13 = RhythmKind
    bool        is_critical_hit = false;
    bool        is_harmful      = false;
    bool        stabilizes      = false; // Stops deterioration timer!
};

struct LabReportItem {
    std::string id;        // e.g. "ecg12", "cbc", "bmp", "abg", "trop", "cxr", "head_ct", "efast", "btpa"
    std::string label;
    std::string result;
    int         delay_min = 0; // 0 = bedside instant, 3 = lab, 6 = CT/MR
    bool        abnormal  = false;
};

// Single Source of Truth for BOTH Built-in & Permanent AI-Generated Cases!
struct CaseBlueprint {
    std::string id;              // "case_001" or "ai_0001"
    bool        is_ai_generated = false;
    Specialty   specialty       = Specialty::Emergency;
    Difficulty  difficulty      = Difficulty::Intern;
    std::string title;           // Short case title ("Kar Kürerken Göğüs Ağrısı")
    std::string patient_name;    // "Ayşe Yılmaz"
    int         age             = 55;
    std::string sex;             // "K" or "E"
    int         height_cm       = 166;
    int         weight_kg       = 72;
    std::string code_status;     // "Full Code"

    // Full Code Triage & Opening Screen
    std::string ems_report;
    std::string triage_note;
    std::string across_room;     // Live appearance strip ("Soluk, soğuk terli, göğsünü tutuyor")

    // Ground Truth (Hidden from player until Handoff/Debrief!)
    std::string true_diagnosis;
    int         correct_disposition = 0; // 0..5
    std::string correct_consult;         // e.g. "Kardiyoloji"
    std::string pathophysiology;
    std::string attending_hint;

    // Initial Physiology & Sensory Parameters
    VitalSigns     initial_vitals{};
    HeartSoundKind heart_sound = HeartSoundKind::Normal;
    LungSoundKind  lung_sound  = LungSoundKind::NormalVesicular;
    int            pupil_r_mm  = 3;  // 1..8 mm
    int            pupil_l_mm  = 3;
    bool           pupil_r_rx  = true;
    bool           pupil_l_rx  = true;
    std::array<int, 9> abd_pain = {0, 0, 0, 0, 0, 0, 0, 0, 0}; // 0..3 per quadrant

    // Deterioration profile if not stabilized in time
    int         deteriorate_every_min = 4; // Every N simulated minutes
    int         det_d_sbp  = -8;
    int         det_d_spo2 = -3;
    int         det_d_hr   = 6;
    std::string det_warning;

    // Structured History (OPQRST + AMPLE)
    std::string hx_hpi;
    std::string hx_pmh;
    std::string hx_meds;
    std::string hx_allergies;
    std::string hx_social;

    // 11 Full Code Physical Exam Systems
    std::array<std::string, kExamSystemCount> exam_findings;

    // Investigations (Labs & Imaging)
    std::vector<LabReportItem> labs;

    // Critical Actions Checklist & Causal Rules
    std::vector<std::string> critical_action_ids;
    std::vector<std::string> critical_action_labels;
    std::vector<CausalRule>  rules;

    // Suggested differentials (distractors + true dx)
    std::vector<std::string> differential_pool;
    std::string teaching_points[3];
};

struct PendingOrder {
    std::string id;
    std::string label;
    std::string result;
    int         ready_at_min = 0;
    bool        abnormal     = false;
    bool        delivered    = false;
};

struct ChartEntry {
    int         minute = 0;
    std::string speaker; // "HASTA", "MUAYENE", "TETKİK", "TEDAVİ", "KONSÜLT.", "HEMŞİRE", "ALARM"
    std::string text;
    Urgency     urgency = Urgency::Info;
};

struct DebriefReport {
    int         total_score      = 0;
    int         critical_score   = 0;
    int         exam_score       = 0;
    int         workup_score     = 0;
    int         safety_score     = 100;
    int         dx_dispo_score   = 0;
    bool        patient_survived = true;
    std::string chosen_dx;
    int         chosen_dispo     = 0;
    std::string ai_feedback;     // Personalized Gemini evaluation (or local fallback)
    std::vector<std::string> done_criticals;
    std::vector<std::string> missed_criticals;
    std::vector<std::string> harmful_actions;
};

struct LiveSimState {
    bool        active           = false;
    bool        in_triage_intro  = true;
    bool        finished         = false;
    int         elapsed_min      = 0;
    int         last_det_min     = 0;
    bool        stabilized       = false;
    bool        monitor_on       = false;
    bool        iv_access        = false;
    bool        oxygen_on        = false;
    bool        intubated        = false;
    bool        defib_pads       = false;

    VitalSigns  vitals{};
    std::string status_banner;

    std::array<bool, kExamSystemCount> exam_done{};
    std::array<bool, kExamSystemCount> exam_interp_shown{};
    std::vector<std::string>           actions_taken;
    std::vector<std::string>           criticals_hit;
    std::vector<std::string>           harmful_log;
    std::vector<std::string>           consults_called;
    std::vector<std::string>           differentials;
    std::vector<PendingOrder>          orders;
    std::vector<ChartEntry>            chart;

    int         selected_dispo   = 0;
    int         selected_dx_idx  = 0;
    DebriefReport debrief{};
};

struct AppConfig {
    uint32_t   schema_version = kSchemaVersion;
    ThemeMode  theme          = ThemeMode::ClinicLight;
    ApiProfile api_profile    = ApiProfile::HybridProFlash;
    bool       sound_enabled  = true;
    bool       ssl_verify     = true; // Verify GTS TLS certs (user can toggle if 3DS clock is wrong!)
    bool       depth_3d       = false;
};

struct CaseRecord {
    std::string case_id;
    int         best_score = 0;
    int         plays      = 0;
};

struct UserStats {
    uint32_t                cases_completed = 0;
    uint32_t                ai_cases_created= 0;
    uint32_t                total_score_sum = 0;
    std::vector<CaseRecord> records;

    int best_score_for(const std::string& id) const noexcept {
        for (const auto& r : records) if (r.case_id == id) return r.best_score;
        return -1;
    }
    void record_play(const std::string& id, int score) {
        ++cases_completed;
        total_score_sum += static_cast<uint32_t>(std::max(0, score));
        for (auto& r : records) {
            if (r.case_id == id) {
                ++r.plays;
                if (score > r.best_score) r.best_score = score;
                return;
            }
        }
        records.push_back(CaseRecord{id, score, 1});
    }
};

} // namespace medsim3ds
