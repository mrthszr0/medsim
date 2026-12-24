#include "case_store.hpp"
#include "../core/json_util.hpp"
#include "../core/utf8_sanitize.hpp"

#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

namespace medsim3ds {
namespace storage {

namespace {

void mkdir_p(const std::string& p) { mkdir(p.c_str(), 0777); }

bool read_text(const std::string& path, std::string& out) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream ss;
    ss << ifs.rdbuf();
    out = ss.str();
    return true;
}

std::string trim_key(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c > 0x20 && c < 0x7F) o.push_back(c);
    }
    return o;
}

} // namespace

void ensure_directories(const std::string& root_dir) {
    if (root_dir.rfind("sdmc:/3ds/", 0) == 0) mkdir_p("sdmc:/3ds");
    mkdir_p(root_dir);
    mkdir_p(root_dir + "/cases");
}

bool atomic_write_text(const std::string& path, const std::string& content) {
    std::string tmp = path + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = true;
    if (!content.empty()) ok = (std::fwrite(content.data(), 1, content.size(), f) == content.size());
    if (ok && std::fflush(f) != 0) ok = false;
    if (ok) fsync(fileno(f));
    std::fclose(f);
    if (!ok) { std::remove(tmp.c_str()); return false; }
    std::remove(path.c_str());
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        std::remove(tmp.c_str());
        return false;
    }
    return true;
}

bool save_all(const AppConfig& cfg, const UserStats& stats, const std::string& root_dir) {
    ensure_directories(root_dir);
    std::ostringstream co;
    co << "{\n"
       << "  \"schema_version\": " << cfg.schema_version << ",\n"
       << "  \"theme\": " << static_cast<int>(cfg.theme) << ",\n"
       << "  \"api_profile\": " << static_cast<int>(cfg.api_profile) << ",\n"
       << "  \"sound_enabled\": " << (cfg.sound_enabled ? "true" : "false") << ",\n"
       << "  \"ssl_verify\": " << (cfg.ssl_verify ? "true" : "false") << ",\n"
       << "  \"depth_3d\": " << (cfg.depth_3d ? "true" : "false") << "\n"
       << "}\n";

    std::ostringstream so;
    so << "{\n"
       << "  \"schema_version\": " << kSchemaVersion << ",\n"
       << "  \"cases_completed\": " << stats.cases_completed << ",\n"
       << "  \"ai_cases_created\": " << stats.ai_cases_created << ",\n"
       << "  \"total_score_sum\": " << stats.total_score_sum << ",\n"
       << "  \"records\": [";
    for (size_t i = 0; i < stats.records.size(); ++i) {
        const auto& r = stats.records[i];
        so << "{\"id\":" << json::escape_str(r.case_id) << ",\"best\":" << r.best_score
           << ",\"plays\":" << r.plays << "}" << (i + 1 < stats.records.size() ? "," : "");
    }
    so << "]\n}\n";

    return atomic_write_text(root_dir + "/config.json", co.str()) &&
           atomic_write_text(root_dir + "/stats.json", so.str());
}

bool load_all(AppConfig& cfg, UserStats& stats, const std::string& root_dir) {
    ensure_directories(root_dir);
    bool any = false;
    std::string raw;
    if (read_text(root_dir + "/config.json", raw)) {
        json::Value j;
        if (json::parse_object_tolerant(raw, j)) {
            cfg.theme         = static_cast<ThemeMode>(std::clamp(j.get_int("theme", static_cast<int>(ThemeMode::ClinicLight)), 0, static_cast<int>(kThemeCount) - 1));
            cfg.api_profile   = static_cast<ApiProfile>(std::clamp(j.get_int("api_profile", 0), 0, static_cast<int>(kApiProfileCount) - 1));
            cfg.sound_enabled = j.get_bool("sound_enabled", true);
            cfg.ssl_verify    = j.get_bool("ssl_verify", true);
            cfg.depth_3d      = j.get_bool("depth_3d", false);
            any = true;
        }
    }
    if (read_text(root_dir + "/stats.json", raw)) {
        json::Value j;
        if (json::parse_object_tolerant(raw, j)) {
            stats.cases_completed  = static_cast<uint32_t>(std::max(0, j.get_int("cases_completed", 0)));
            stats.ai_cases_created = static_cast<uint32_t>(std::max(0, j.get_int("ai_cases_created", 0)));
            stats.total_score_sum  = static_cast<uint32_t>(std::max(0, j.get_int("total_score_sum", 0)));
            stats.records.clear();
            if (const json::Value* arr = j.get("records"); arr && arr->type == json::Value::Type::Array) {
                for (const auto& it : arr->arr) {
                    if (it.type == json::Value::Type::Object) {
                        std::string cid = it.get_str("id", "");
                        if (!cid.empty()) {
                            stats.records.push_back(CaseRecord{cid, std::clamp(it.get_int("best", 0), 0, 100), std::max(0, it.get_int("plays", 0))});
                        }
                    }
                }
            }
            any = true;
        }
    }
    return any;
}

std::string load_api_key(const std::string& root_dir) {
    ensure_directories(root_dir);
    std::string raw;
    if (!read_text(root_dir + "/api_key.txt", raw)) return "";
    return trim_key(raw);
}

bool save_api_key(const std::string& key, const std::string& root_dir) {
    ensure_directories(root_dir);
    return atomic_write_text(root_dir + "/api_key.txt", trim_key(key) + "\n");
}

// ==============================================================================
// STRICT CASEBLUEPRINT JSON PARSER & VALIDATOR (For Permanent AI-Generated Cases!)
// ==============================================================================
bool parse_case_blueprint_json(const std::string& raw_json, CaseBlueprint& out, std::string& err_msg) {
    json::Value j;
    if (!json::parse_object_tolerant(raw_json, j)) {
        err_msg = "Vaka JSON formatı geçersiz.";
        return false;
    }

    CaseBlueprint bp{};
    bp.id              = j.get_clean_str("id", "", 32);
    bp.is_ai_generated = j.get_bool("is_ai_generated", true);
    bp.specialty       = static_cast<Specialty>(std::clamp(j.get_int("specialty", 0), 0, kSpecialtyCount - 1));
    bp.difficulty      = static_cast<Difficulty>(std::clamp(j.get_int("difficulty", 1), 0, kDifficultyCount - 1));
    bp.title           = j.get_clean_str("title", "", 72);
    bp.patient_name    = j.get_clean_str("patient_name", "Hasta", 48);
    bp.age             = std::clamp(j.get_int("age", 52), 1, 100);
    bp.sex             = j.get_clean_str("sex", "K", 4);
    bp.height_cm       = std::clamp(j.get_int("height_cm", 168), 50, 215);
    bp.weight_kg       = std::clamp(j.get_int("weight_kg", 72), 4, 180);
    bp.code_status     = j.get_clean_str("code_status", "Full Code", 24);

    bp.ems_report      = j.get_clean_str("ems_report", "Hasta ayaktan başvurdu.", 180);
    bp.triage_note     = j.get_clean_str("triage_note", "", 240);
    bp.across_room     = j.get_clean_str("across_room", "Akut sıkıntılı görünümde.", 120);
    bp.true_diagnosis  = j.get_clean_str("true_diagnosis", "", 84);
    bp.correct_disposition = std::clamp(j.get_int("correct_disposition", 0), 0, kDispositionCount - 1);
    bp.correct_consult = j.get_clean_str("correct_consult", "Acil / YBÜ", 48);
    bp.pathophysiology = j.get_clean_str("pathophysiology", "Klinik değerlendirme tamamlandı.", 260);
    bp.attending_hint  = j.get_clean_str("attending_hint", "ABCDE sırasını izle ve ölümcül nedenleri dışla.", 160);

    if (bp.title.empty() || bp.true_diagnosis.empty() || bp.triage_note.empty()) {
        err_msg = "Vaka başlığı, triyaj notu veya kesin tanı alanı eksik.";
        return false;
    }

    // Vitals (strict physiological clamping!)
    if (const json::Value* v = j.get("initial_vitals"); v && v->type == json::Value::Type::Object) {
        bp.initial_vitals.hr      = v->get_int("hr", 96);
        bp.initial_vitals.sbp     = v->get_int("sbp", 110);
        bp.initial_vitals.dbp     = v->get_int("dbp", 70);
        bp.initial_vitals.spo2    = v->get_int("spo2", 95);
        bp.initial_vitals.rr      = v->get_int("rr", 20);
        bp.initial_vitals.temp_c  = static_cast<float>(v->get_num("temp_c", 37.0));
        bp.initial_vitals.gcs     = v->get_int("gcs", 15);
        bp.initial_vitals.glucose = v->get_int("glucose", 105);
        bp.initial_vitals.rhythm  = static_cast<RhythmKind>(std::clamp(v->get_int("rhythm", 0), 0, kRhythmKindCount - 1));
    }
    bp.initial_vitals.clamp_physiological();

    bp.heart_sound = static_cast<HeartSoundKind>(std::clamp(j.get_int("heart_sound", 0), 0, 5));
    bp.lung_sound  = static_cast<LungSoundKind>(std::clamp(j.get_int("lung_sound", 0), 0, 5));
    bp.pupil_r_mm  = std::clamp(j.get_int("pupil_r_mm", 3), 1, 8);
    bp.pupil_l_mm  = std::clamp(j.get_int("pupil_l_mm", 3), 1, 8);
    bp.pupil_r_rx  = j.get_bool("pupil_r_rx", true);
    bp.pupil_l_rx  = j.get_bool("pupil_l_rx", true);

    if (const json::Value* ap = j.get("abd_pain"); ap && ap->type == json::Value::Type::Array) {
        for (size_t i = 0; i < 9 && i < ap->arr.size(); ++i) {
            bp.abd_pain[i] = std::clamp(static_cast<int>(ap->arr[i].num), 0, 3);
        }
    }

    bp.deteriorate_every_min = std::clamp(j.get_int("deteriorate_every_min", 4), 2, 12);
    bp.det_d_sbp  = std::clamp(j.get_int("det_d_sbp", -8), -30, 10);
    bp.det_d_spo2 = std::clamp(j.get_int("det_d_spo2", -2), -12, 0);
    bp.det_d_hr   = std::clamp(j.get_int("det_d_hr", 6), -20, 25);
    bp.det_warning = j.get_clean_str("det_warning", "Hasta hemodinamik olarak kötüleşiyor!", 130);

    bp.hx_hpi       = j.get_clean_str("hx_hpi", bp.triage_note, 220);
    bp.hx_pmh       = j.get_clean_str("hx_pmh", "Bilinen ek hastalık belirtmedi.", 160);
    bp.hx_meds      = j.get_clean_str("hx_meds", "Düzenli ilaç kullanımı yok.", 160);
    bp.hx_allergies = j.get_clean_str("hx_allergies", "Bilinen ilaç alerjisi yok.", 120);
    bp.hx_social    = j.get_clean_str("hx_social", "Sigara/alkol öyküsü sorgulandı.", 140);

    for (int i = 0; i < kExamSystemCount; ++i) bp.exam_findings[static_cast<size_t>(i)] = "Belirgin patolojik bulgu saptanmadı.";
    if (const json::Value* ex = j.get("exam_findings"); ex && ex->type == json::Value::Type::Array) {
        for (size_t i = 0; i < kExamSystemCount && i < ex->arr.size(); ++i) {
            std::string s = text::sanitize_for_3ds(ex->arr[i].str, 180);
            if (!s.empty()) bp.exam_findings[i] = s;
        }
    }

    if (const json::Value* ls = j.get("labs"); ls && ls->type == json::Value::Type::Array) {
        for (const auto& it : ls->arr) {
            if (it.type != json::Value::Type::Object) continue;
            LabReportItem li{};
            li.id        = it.get_clean_str("id", "", 24);
            li.label     = it.get_clean_str("label", li.id, 44);
            li.result    = it.get_clean_str("result", "", 190);
            li.delay_min = std::clamp(it.get_int("delay_min", 2), 0, 10);
            li.abnormal  = it.get_bool("abnormal", false);
            if (!li.id.empty() && !li.result.empty()) bp.labs.push_back(std::move(li));
        }
    }

    if (const json::Value* ca = j.get("critical_action_ids"); ca && ca->type == json::Value::Type::Array) {
        for (const auto& it : ca->arr) {
            std::string s = text::sanitize_for_3ds(it.str, 32);
            if (!s.empty()) bp.critical_action_ids.push_back(s);
        }
    }
    if (const json::Value* cl = j.get("critical_action_labels"); cl && cl->type == json::Value::Type::Array) {
        for (const auto& it : cl->arr) {
            std::string s = text::sanitize_for_3ds(it.str, 72);
            if (!s.empty()) bp.critical_action_labels.push_back(s);
        }
    }
    while (bp.critical_action_labels.size() < bp.critical_action_ids.size()) {
        bp.critical_action_labels.push_back(bp.critical_action_ids[bp.critical_action_labels.size()]);
    }

    if (const json::Value* rl = j.get("rules"); rl && rl->type == json::Value::Type::Array) {
        for (const auto& it : rl->arr) {
            if (it.type != json::Value::Type::Object) continue;
            CausalRule cr{};
            cr.trigger_id      = it.get_clean_str("trigger_id", "", 32);
            cr.message         = it.get_clean_str("message", "Müdahale uygulandı.", 160);
            cr.d_hr            = std::clamp(it.get_int("d_hr", 0), -80, 80);
            cr.d_sbp           = std::clamp(it.get_int("d_sbp", 0), -80, 80);
            cr.d_dbp           = std::clamp(it.get_int("d_dbp", 0), -50, 50);
            cr.d_spo2          = std::clamp(it.get_int("d_spo2", 0), -30, 25);
            cr.d_rr            = std::clamp(it.get_int("d_rr", 0), -20, 20);
            cr.d_gcs           = std::clamp(it.get_int("d_gcs", 0), -10, 10);
            cr.new_rhythm      = std::clamp(it.get_int("new_rhythm", -1), -1, kRhythmKindCount - 1);
            cr.is_critical_hit = it.get_bool("is_critical_hit", false);
            cr.is_harmful      = it.get_bool("is_harmful", false);
            cr.stabilizes      = it.get_bool("stabilizes", false);
            if (!cr.trigger_id.empty()) bp.rules.push_back(std::move(cr));
        }
    }

    if (const json::Value* dp = j.get("differential_pool"); dp && dp->type == json::Value::Type::Array) {
        for (const auto& it : dp->arr) {
            std::string s = text::sanitize_for_3ds(it.str, 64);
            if (!s.empty()) bp.differential_pool.push_back(s);
        }
    }
    bool has_true = false;
    for (const auto& d : bp.differential_pool) if (d == bp.true_diagnosis) has_true = true;
    if (!has_true) bp.differential_pool.insert(bp.differential_pool.begin(), bp.true_diagnosis);

    if (const json::Value* tp = j.get("teaching_points"); tp && tp->type == json::Value::Type::Array) {
        for (size_t i = 0; i < 3 && i < tp->arr.size(); ++i) {
            bp.teaching_points[i] = text::sanitize_for_3ds(tp->arr[i].str, 160);
        }
    }
    for (int i = 0; i < 3; ++i) {
        if (bp.teaching_points[i].empty()) bp.teaching_points[i] = "Önce ABCDE ve kırmızı bayrak ekartasyonu yap.";
    }

    out = std::move(bp);
    return true;
}

std::string serialize_case_blueprint_json(const CaseBlueprint& bp) {
    std::ostringstream o;
    o << "{\n"
      << "  \"id\": " << json::escape_str(bp.id) << ",\n"
      << "  \"is_ai_generated\": " << (bp.is_ai_generated ? "true" : "false") << ",\n"
      << "  \"specialty\": " << static_cast<int>(bp.specialty) << ",\n"
      << "  \"difficulty\": " << static_cast<int>(bp.difficulty) << ",\n"
      << "  \"title\": " << json::escape_str(bp.title) << ",\n"
      << "  \"patient_name\": " << json::escape_str(bp.patient_name) << ",\n"
      << "  \"age\": " << bp.age << ",\n"
      << "  \"sex\": " << json::escape_str(bp.sex) << ",\n"
      << "  \"height_cm\": " << bp.height_cm << ",\n"
      << "  \"weight_kg\": " << bp.weight_kg << ",\n"
      << "  \"code_status\": " << json::escape_str(bp.code_status) << ",\n"
      << "  \"ems_report\": " << json::escape_str(bp.ems_report) << ",\n"
      << "  \"triage_note\": " << json::escape_str(bp.triage_note) << ",\n"
      << "  \"across_room\": " << json::escape_str(bp.across_room) << ",\n"
      << "  \"true_diagnosis\": " << json::escape_str(bp.true_diagnosis) << ",\n"
      << "  \"correct_disposition\": " << bp.correct_disposition << ",\n"
      << "  \"correct_consult\": " << json::escape_str(bp.correct_consult) << ",\n"
      << "  \"pathophysiology\": " << json::escape_str(bp.pathophysiology) << ",\n"
      << "  \"attending_hint\": " << json::escape_str(bp.attending_hint) << ",\n"
      << "  \"initial_vitals\": {\"hr\":" << bp.initial_vitals.hr << ",\"sbp\":" << bp.initial_vitals.sbp
      << ",\"dbp\":" << bp.initial_vitals.dbp << ",\"spo2\":" << bp.initial_vitals.spo2
      << ",\"rr\":" << bp.initial_vitals.rr << ",\"temp_c\":" << bp.initial_vitals.temp_c
      << ",\"gcs\":" << bp.initial_vitals.gcs << ",\"glucose\":" << bp.initial_vitals.glucose
      << ",\"rhythm\":" << static_cast<int>(bp.initial_vitals.rhythm) << "},\n"
      << "  \"heart_sound\": " << static_cast<int>(bp.heart_sound) << ",\n"
      << "  \"lung_sound\": " << static_cast<int>(bp.lung_sound) << ",\n"
      << "  \"pupil_r_mm\": " << bp.pupil_r_mm << ", \"pupil_l_mm\": " << bp.pupil_l_mm
      << ", \"pupil_r_rx\": " << (bp.pupil_r_rx ? "true" : "false")
      << ", \"pupil_l_rx\": " << (bp.pupil_l_rx ? "true" : "false") << ",\n"
      << "  \"abd_pain\": [";
    for (size_t i = 0; i < 9; ++i) o << bp.abd_pain[i] << (i < 8 ? "," : "");
    o << "],\n"
      << "  \"deteriorate_every_min\": " << bp.deteriorate_every_min
      << ", \"det_d_sbp\": " << bp.det_d_sbp << ", \"det_d_spo2\": " << bp.det_d_spo2
      << ", \"det_d_hr\": " << bp.det_d_hr << ", \"det_warning\": " << json::escape_str(bp.det_warning) << ",\n"
      << "  \"hx_hpi\": " << json::escape_str(bp.hx_hpi) << ",\n"
      << "  \"hx_pmh\": " << json::escape_str(bp.hx_pmh) << ",\n"
      << "  \"hx_meds\": " << json::escape_str(bp.hx_meds) << ",\n"
      << "  \"hx_allergies\": " << json::escape_str(bp.hx_allergies) << ",\n"
      << "  \"hx_social\": " << json::escape_str(bp.hx_social) << ",\n"
      << "  \"exam_findings\": [";
    for (size_t i = 0; i < kExamSystemCount; ++i) {
        o << json::escape_str(bp.exam_findings[i]) << (i + 1 < kExamSystemCount ? "," : "");
    }
    o << "],\n  \"labs\": [";
    for (size_t i = 0; i < bp.labs.size(); ++i) {
        const auto& l = bp.labs[i];
        o << "{\"id\":" << json::escape_str(l.id) << ",\"label\":" << json::escape_str(l.label)
          << ",\"result\":" << json::escape_str(l.result) << ",\"delay_min\":" << l.delay_min
          << ",\"abnormal\":" << (l.abnormal ? "true" : "false") << "}" << (i + 1 < bp.labs.size() ? "," : "");
    }
    o << "],\n  \"critical_action_ids\": [";
    for (size_t i = 0; i < bp.critical_action_ids.size(); ++i)
        o << json::escape_str(bp.critical_action_ids[i]) << (i + 1 < bp.critical_action_ids.size() ? "," : "");
    o << "],\n  \"critical_action_labels\": [";
    for (size_t i = 0; i < bp.critical_action_labels.size(); ++i)
        o << json::escape_str(bp.critical_action_labels[i]) << (i + 1 < bp.critical_action_labels.size() ? "," : "");
    o << "],\n  \"rules\": [";
    for (size_t i = 0; i < bp.rules.size(); ++i) {
        const auto& r = bp.rules[i];
        o << "{\"trigger_id\":" << json::escape_str(r.trigger_id) << ",\"message\":" << json::escape_str(r.message)
          << ",\"d_hr\":" << r.d_hr << ",\"d_sbp\":" << r.d_sbp << ",\"d_dbp\":" << r.d_dbp
          << ",\"d_spo2\":" << r.d_spo2 << ",\"d_rr\":" << r.d_rr << ",\"d_gcs\":" << r.d_gcs
          << ",\"new_rhythm\":" << r.new_rhythm << ",\"is_critical_hit\":" << (r.is_critical_hit ? "true" : "false")
          << ",\"is_harmful\":" << (r.is_harmful ? "true" : "false")
          << ",\"stabilizes\":" << (r.stabilizes ? "true" : "false") << "}" << (i + 1 < bp.rules.size() ? "," : "");
    }
    o << "],\n  \"differential_pool\": [";
    for (size_t i = 0; i < bp.differential_pool.size(); ++i)
        o << json::escape_str(bp.differential_pool[i]) << (i + 1 < bp.differential_pool.size() ? "," : "");
    o << "],\n  \"teaching_points\": ["
      << json::escape_str(bp.teaching_points[0]) << ","
      << json::escape_str(bp.teaching_points[1]) << ","
      << json::escape_str(bp.teaching_points[2]) << "]\n}\n";
    return o.str();
}

bool save_ai_case(CaseBlueprint& bp, const std::string& root_dir) {
    ensure_directories(root_dir);
    std::string dir = root_dir + "/cases";

    // Assign next sequential ai_XXXX id if empty
    if (bp.id.empty() || bp.id.rfind("ai_", 0) != 0) {
        int max_n = 0;
        if (DIR* d = opendir(dir.c_str())) {
            while (struct dirent* ent = readdir(d)) {
                int num = 0;
                if (std::sscanf(ent->d_name, "ai_%d.json", &num) == 1) {
                    if (num > max_n) max_n = num;
                }
            }
            closedir(d);
        }
        char buf[24];
        std::snprintf(buf, sizeof(buf), "ai_%04d", max_n + 1);
        bp.id = buf;
    }
    bp.is_ai_generated = true;
    return atomic_write_text(dir + "/" + bp.id + ".json", serialize_case_blueprint_json(bp));
}

std::vector<CaseBlueprint> load_all_ai_cases(const std::string& root_dir) {
    ensure_directories(root_dir);
    std::vector<std::string> files;
    std::string dir = root_dir + "/cases";
    if (DIR* d = opendir(dir.c_str())) {
        while (struct dirent* ent = readdir(d)) {
            std::string fn = ent->d_name;
            if (fn.size() > 5 && fn.substr(fn.size() - 5) == ".json") files.push_back(fn);
        }
        closedir(d);
    }
    std::sort(files.begin(), files.end());

    std::vector<CaseBlueprint> out;
    for (const auto& fn : files) {
        std::string raw, err;
        CaseBlueprint bp{};
        if (read_text(dir + "/" + fn, raw) && parse_case_blueprint_json(raw, bp, err)) {
            bp.is_ai_generated = true;
            out.push_back(std::move(bp));
        }
    }
    return out;
}

} // namespace storage
} // namespace medsim3ds
