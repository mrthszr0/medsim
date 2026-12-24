#include "core/action_catalog.hpp"
#include "core/ai_prompts.hpp"
#include "core/builtin_cases.hpp"
#include "core/json_util.hpp"
#include "core/sim_engine.hpp"
#include "core/sim_models.hpp"
#include "core/utf8_sanitize.hpp"
#include "core/waveform_engine.hpp"
#include "net/gemini_client.hpp"
#include "storage/case_store.hpp"
#include "ui/theme.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>

using namespace medsim3ds;

static int g_tests = 0;

#define RUN_TEST(fn) do { \
    fn(); \
    ++g_tests; \
    std::printf("[PASS] %s\n", #fn); \
} while (0)

static net::GeminiResult mock_gemini_router(const std::string&, const std::string&, const std::string& usr) {
    net::GeminiResult r{};
    r.ok = true; r.http_code = 200;
    if (usr.find("Baglanti testi") != std::string::npos) {
        r.text = "{\"ok\":true,\"msg\":\"Baglanti basarili!\"}";
    } else if (usr.find("DOKTORUN KOMUTU") != std::string::npos) {
        r.text = "{\"speaker\":\"SONUC\",\"reply\":\"Serum Triptaz sonucu cikti: belirgin yuksek!\",\"lab_label\":\"Serum Triptaz\",\"lab_result\":\"48 ng/mL (Normal <11.4)\",\"lab_abnormal\":true,\"d_hr\":-4,\"d_sbp\":2,\"d_dbp\":1,\"d_spo2\":0,\"d_rr\":0,\"d_gcs\":0,\"new_rhythm\":-1,\"is_critical_hit\":false,\"is_harmful\":false,\"stabilizes\":false}";
    } else if (usr.find("Brans:") != std::string::npos) {
        r.text = "{\"candidates\":[{\"content\":{\"parts\":[{\"text\":\"```json\\n{\\\"specialty\\\":3,\\\"difficulty\\\":1,\\\"title\\\":\\\"Akut Menenjit Vakasi\\\",\\\"patient_name\\\":\\\"Berk Kaya\\\",\\\"age\\\":23,\\\"sex\\\":\\\"E\\\",\\\"height_cm\\\":178,\\\"weight_kg\\\":75,\\\"code_status\\\":\\\"Full Code\\\",\\\"ems_report\\\":\\\"112 getirdi.\\\",\\\"triage_note\\\":\\\"23E 39.6C ates, ense sertligi ve petesiler!\\\",\\\"across_room\\\":\\\"Konfuze, fotofobik.\\\",\\\"true_diagnosis\\\":\\\"Akut Bakteriyel Menenjit\\\",\\\"correct_disposition\\\":0,\\\"correct_consult\\\":\\\"Enfeksiyon\\\",\\\"pathophysiology\\\":\\\"N. meningitidis meninks inflamasyonu.\\\",\\\"attending_hint\\\":\\\"Kultur al ve BT beklemeden Seftriakson+Deksa basla!\\\",\\\"initial_vitals\\\":{\\\"hr\\\":122,\\\"sbp\\\":88,\\\"dbp\\\":54,\\\"spo2\\\":95,\\\"rr\\\":24,\\\"temp_c\\\":39.6,\\\"gcs\\\":13,\\\"glucose\\\":104,\\\"rhythm\\\":1},\\\"heart_sound\\\":0,\\\"lung_sound\\\":0,\\\"pupil_r_mm\\\":3,\\\"pupil_l_mm\\\":3,\\\"pupil_r_rx\\\":true,\\\"pupil_l_rx\\\":true,\\\"abd_pain\\\":[0,0,0,0,0,0,0,0,0],\\\"deteriorate_every_min\\\":4,\\\"det_d_sbp\\\":-8,\\\"det_d_spo2\\\":-2,\\\"det_d_hr\\\":6,\\\"det_warning\\\":\\\"Septik sok derinlesiyor!\\\",\\\"hx_hpi\\\":\\\"12 saattir siddetli bas agrisi ve ates.\\\",\\\"hx_pmh\\\":\\\"Yok.\\\",\\\"hx_meds\\\":\\\"Yok.\\\",\\\"hx_allergies\\\":\\\"Yok.\\\",\\\"hx_social\\\":\\\"Yurtta kaliyor.\\\",\\\"exam_findings\\\":[\\\"Fotofobi\\\",\\\"Ense sertligi +\\\",\\\"Tasikardi\\\",\\\"Temiz\\\",\\\"Yumusak\\\",\\\"Normal\\\",\\\"Normal\\\",\\\"Normal\\\",\\\"Bacakta solmayan petesiler\\\",\\\"GKS 13 Kernig +\\\",\\\"Konfuze\\\"],\\\"labs\\\":[{\\\"id\\\":\\\"cult\\\",\\\"label\\\":\\\"Kan Kulturu\\\",\\\"result\\\":\\\"Alindi.\\\",\\\"delay_min\\\":1,\\\"abnormal\\\":true}],\\\"critical_action_ids\\\":[\\\"cult\\\",\\\"med_abx\\\"],\\\"critical_action_labels\\\":[\\\"Kan Kulturu\\\",\\\"Hemen IV Seftriakson+Deksa\\\"],\\\"rules\\\":[{\\\"trigger_id\\\":\\\"med_abx\\\",\\\"message\\\":\\\"Ampirik IV Seftriakson+Vanko+Deksa baslandi!\\\",\\\"d_hr\\\":-14,\\\"d_sbp\\\":14,\\\"d_dbp\\\":8,\\\"d_spo2\\\":2,\\\"d_rr\\\":-4,\\\"d_gcs\\\":1,\\\"new_rhythm\\\":0,\\\"is_critical_hit\\\":true,\\\"is_harmful\\\":false,\\\"stabilizes\\\":true}],\\\"differential_pool\\\":[\\\"Akut Bakteriyel Menenjit\\\",\\\"Subaraknoid Kanama\\\",\\\"Migren\\\"],\\\"teaching_points\\\":[\\\"Antibiyotik BT/LP yuzunden asla geciktirilmez!\\\",\\\"Deksametazon ilk AB ile verilir.\\\",\\\"Damlacik izolasyonu uygula.\\\"]}\\n```\"}]}}]}";
    } else {
        r.text = "{\"feedback\":\"Hizli ve dogru stabilizasyon yaptin!\"}";
    }
    return r;
}

static void test_sanitizer_json_and_waveforms() {
    std::string clean = text::sanitize_for_3ds("“Test” — 50 µg β-hCG ✅ café \xF0\x9F\x9A\x91 \n OK");
    assert(clean.find("mc") != std::string::npos && clean.find("beta-hCG") != std::string::npos);
    assert(clean.find('\n') == std::string::npos);

    json::Value jv;
    assert(json::parse_object_tolerant("```json\n{\"k\":\"\\u015f\\u0131k\",\"n\":42,}\n```", jv));
    assert(jv.get_str("k") == "şık" && jv.get_int("n") == 42);

    for (int r = 0; r < kRhythmKindCount; ++r) {
        VitalSigns v{}; v.rhythm = static_cast<RhythmKind>(r); v.hr = 95; v.sbp = 115;
        for (int ld = 0; ld < 12; ++ld) {
            double mv = wave::sample_ecg_mv(v, ld, 0.25);
            assert(std::isfinite(mv) && std::abs(mv) < 5.0);
        }
        assert(std::isfinite(wave::sample_pleth(v, 0.30)));
    }
}

static void test_12_builtin_cases_and_causal_traps() {
    auto cases = builtin::build_builtin_cases();
    assert(cases.size() == 12);

    // RV MI + Nitroglycerin trap
    LiveSimState s1{};
    sim::start_case(cases[0], s1);
    int sbp0 = s1.vitals.sbp;
    sim::perform_intervention(cases[0], s1, "med_nitro");
    assert(s1.vitals.sbp <= sbp0 - 25 && !s1.harmful_log.empty());
    sim::perform_intervention(cases[0], s1, "med_ns");
    assert(s1.stabilized);

    // DKA K+ 2.9 Insulin-before-KCl -> VF -> 200J Defib ROSC
    LiveSimState s4{};
    sim::start_case(cases[3], s4);
    sim::perform_intervention(cases[3], s4, "med_insul");
    assert(s4.vitals.rhythm == RhythmKind::Vfib);
    sim::perform_intervention(cases[3], s4, "proc_defib");
    assert(s4.vitals.rhythm == RhythmKind::SinusTachy && s4.vitals.sbp > 70);

    // Tension Pnx needle decompression
    LiveSimState s3{};
    sim::start_case(cases[2], s3);
    sim::perform_intervention(cases[2], s3, "proc_needle");
    assert(s3.stabilized && s3.vitals.spo2 >= 90);
}

static void test_open_world_ai_and_permanent_case_factory() {
    net::init();
    net::set_host_mock(mock_gemini_router);

    std::string root = "/tmp/medsim3ds_unit_sd";
    std::filesystem::remove_all(root);
    assert(storage::save_api_key("AIzaUnitTestKey123", root));
    assert(storage::load_api_key(root) == "AIzaUnitTestKey123");

    // 1. Open-World rare lab request
    auto cases = builtin::build_builtin_cases();
    LiveSimState st{};
    sim::start_case(cases[1], st);
    auto or_res = net::call_gemini_sync("AIzaUnitTestKey123", "gemini-2.5-flash",
                                        ai::open_world_system_prompt(),
                                        ai::open_world_user_prompt(cases[1], st, "TETKIK", "Serum Triptaz iste"), true);
    assert(or_res.ok);
    std::string err;
    assert(sim::apply_ai_arbiter_json(cases[1], st, or_res.text, err));
    bool found_triptaz = false;
    for (const auto& o : st.orders) if (o.label == "Serum Triptaz") found_triptaz = true;
    assert(found_triptaz);

    // 2. Permanent AI Case Factory -> Envelope unwrap -> Validate -> Save -> Reload -> Play!
    auto f_res = net::call_gemini_sync("AIzaUnitTestKey123", "gemini-2.5-pro",
                                       ai::case_factory_system_prompt(),
                                       ai::case_factory_user_prompt(Specialty::Neurology, Difficulty::Intern, "Menenjit", {}), true);
    assert(f_res.ok);
    CaseBlueprint gen_bp{};
    assert(storage::parse_case_blueprint_json(f_res.text, gen_bp, err));
    assert(storage::save_ai_case(gen_bp, root));
    assert(gen_bp.id == "ai_0001");

    // Corrupt file tolerance check
    assert(storage::atomic_write_text(root + "/cases/ai_9999.json", "{invalid"));
    auto loaded = storage::load_all_ai_cases(root);
    assert(loaded.size() == 1 && loaded[0].title == "Akut Menenjit Vakasi");

    // Play the permanently saved AI case and verify OSCE score!
    LiveSimState aist{};
    sim::start_case(loaded[0], aist);
    sim::order_investigation(loaded[0], aist, "cult");
    sim::perform_intervention(loaded[0], aist, "med_abx");
    assert(aist.stabilized);
    sim::finalize_handoff(loaded[0], aist, loaded[0].true_diagnosis, loaded[0].correct_disposition);
    assert(aist.debrief.total_score >= 70 && aist.debrief.patient_survived);

    // Config & Stats save/load
    AppConfig cfg{}; cfg.theme = ThemeMode::PhilipsNavy; cfg.api_profile = ApiProfile::FullPro;
    UserStats stats{}; stats.record_play("ai_0001", aist.debrief.total_score);
    assert(storage::save_all(cfg, stats, root));
    AppConfig lcfg{}; UserStats lstats{};
    assert(storage::load_all(lcfg, lstats, root));
    assert(lcfg.theme == ThemeMode::PhilipsNavy && lstats.best_score_for("ai_0001") == aist.debrief.total_score);

    net::exit();
}

int main() {
    RUN_TEST(test_sanitizer_json_and_waveforms);
    RUN_TEST(test_12_builtin_cases_and_causal_traps);
    RUN_TEST(test_open_world_ai_and_permanent_case_factory);
    std::printf("All %d MedSim3DS v1.0 Final unit tests passed.\n", g_tests);
    return 0;
}
