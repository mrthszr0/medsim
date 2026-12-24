#include "sim_engine.hpp"
#include "json_util.hpp"
#include "utf8_sanitize.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace medsim3ds {
namespace sim {

namespace {

bool vec_contains(const std::vector<std::string>& v, const std::string& s) {
    return std::find(v.begin(), v.end(), s) != v.end();
}

void mark_unique(std::vector<std::string>& v, const std::string& s) {
    if (!s.empty() && !vec_contains(v, s)) v.push_back(s);
}

std::string lower_ascii(const std::string& s) {
    std::string o = s;
    for (char& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return o;
}

void apply_rule(const CaseBlueprint& bp, LiveSimState& st, const CausalRule& r) {
    st.vitals.hr   += r.d_hr;
    st.vitals.sbp  += r.d_sbp;
    st.vitals.dbp  += r.d_dbp;
    st.vitals.spo2 += r.d_spo2;
    st.vitals.rr   += r.d_rr;
    st.vitals.gcs  += r.d_gcs;
    if (r.new_rhythm >= 0 && r.new_rhythm < kRhythmKindCount) {
        st.vitals.rhythm = static_cast<RhythmKind>(r.new_rhythm);
    }
    st.vitals.clamp_physiological();

    if (r.is_critical_hit) mark_unique(st.criticals_hit, r.trigger_id);
    if (r.stabilizes) {
        st.stabilized    = true;
        st.status_banner = "Hasta stabilize ediliyor — vital değerler toparlıyor.";
    }
    if (r.is_harmful) {
        mark_unique(st.harmful_log, r.message);
        add_chart(st, "ALARM", r.message, Urgency::Critical);
    } else {
        add_chart(st, "TEDAVİ", r.message, r.is_critical_hit ? Urgency::Info : Urgency::Caution);
    }
    (void)bp;
}

bool check_matching_rule(const CaseBlueprint& bp, LiveSimState& st, const std::string& action_id) {
    bool hit = false;
    for (const auto& r : bp.rules) {
        if (r.trigger_id == action_id) {
            // Special physiological rule for DKA (case_004): Insulin BEFORE KCl when K+ <3.3 -> VF Arrest!
            if (bp.id == "case_004" && action_id == "med_insul" && !vec_contains(st.actions_taken, "med_kcl")) {
                st.vitals.rhythm = RhythmKind::Vfib;
                st.vitals.clamp_physiological();
                std::string warn = "✕ KRİTİK FİZYOLOJİ HATASI! K+ 2.9 iken önce KCl vermeden İnsülin başlandı -> VF ARREST!";
                mark_unique(st.harmful_log, warn);
                add_chart(st, "ALARM", warn, Urgency::Critical);
                st.status_banner = "ARREST! K+ <3.3'te insülin VF tetikledi -> KPR + 200J Şok + KCl!";
                return true;
            }
            apply_rule(bp, st, r);
            hit = true;
        }
    }
    return hit;
}

} // namespace

void add_chart(LiveSimState& st, const std::string& speaker, const std::string& text, Urgency u) {
    st.chart.push_back(ChartEntry{st.elapsed_min, speaker, text::sanitize_for_3ds(text, 220), u});
    if (st.chart.size() > 64) st.chart.erase(st.chart.begin());
}

void start_case(const CaseBlueprint& bp, LiveSimState& st) {
    st = LiveSimState{};
    st.active          = true;
    st.in_triage_intro = true;
    st.finished        = false;
    st.vitals          = bp.initial_vitals;
    st.vitals.clamp_physiological();
    st.status_banner   = bp.across_room;

    add_chart(st, "TRİYAJ", bp.triage_note, Urgency::Caution);
    if (!bp.ems_report.empty()) add_chart(st, "112/EMS", bp.ems_report, Urgency::Info);
}

bool advance_time(const CaseBlueprint& bp, LiveSimState& st, int delta_min, bool difficulty_fast) {
    if (!st.active || st.finished || delta_min <= 0) return false;
    st.elapsed_min += delta_min;
    bool alarm = false;

    // 1. Deliver pending lab/imaging orders that have matured!
    for (auto& o : st.orders) {
        if (!o.delivered && st.elapsed_min >= o.ready_at_min) {
            o.delivered = true;
            add_chart(st, "SONUÇ", o.label + ": " + o.result, o.abnormal ? Urgency::Caution : Urgency::Info);
            if (vec_contains(bp.critical_action_ids, o.id)) mark_unique(st.criticals_hit, o.id);
        }
    }

    // 2. Run physiological deterioration if patient is NOT stabilized!
    int interval = std::max(2, bp.deteriorate_every_min - (difficulty_fast ? 1 : 0));
    if (!st.stabilized && st.vitals.rhythm != RhythmKind::Vfib && st.vitals.rhythm != RhythmKind::Asystole &&
        (st.elapsed_min - st.last_det_min) >= interval) {
        st.last_det_min = st.elapsed_min;
        st.vitals.sbp  += bp.det_d_sbp;
        st.vitals.dbp  += (bp.det_d_sbp / 2);
        st.vitals.spo2 += bp.det_d_spo2;
        st.vitals.hr   += bp.det_d_hr;
        if (st.vitals.sbp < 62 || st.vitals.spo2 < 72) st.vitals.gcs = std::max(3, st.vitals.gcs - 2);
        st.vitals.clamp_physiological();

        if (st.vitals.sbp <= 48 || st.vitals.spo2 <= 60) {
            st.vitals.rhythm = RhythmKind::Vfib;
            st.vitals.clamp_physiological();
            add_chart(st, "ALARM", "KARDİYAK ARREST (VF)! Derhal KPR + 200J Defibrilasyon!", Urgency::Critical);
            st.status_banner = "KARDİYAK ARREST! KPR + 200 J ŞOK!";
        } else {
            add_chart(st, "ALARM", bp.det_warning, Urgency::Critical);
            st.status_banner = bp.det_warning;
        }
        alarm = true;
    }
    return alarm;
}

bool perform_stabilize(const CaseBlueprint& bp, LiveSimState& st, const std::string& action_id) {
    mark_unique(st.actions_taken, action_id);
    if (vec_contains(bp.critical_action_ids, action_id)) mark_unique(st.criticals_hit, action_id);

    if (action_id == "stab_monitor") {
        st.monitor_on = true;
        add_chart(st, "HEMŞİRE", "Monitör, SpO2 ve otomatik TA bağlandı.", Urgency::Info);
    } else if (action_id == "stab_iv" || action_id == "stab_io") {
        st.iv_access = true;
        add_chart(st, "HEMŞİRE", action_id == "stab_io" ? "Kemik içi (IO) erişim sağlandı!" : "2× 16-18G IV damar yolu açıldı.", Urgency::Info);
    } else if (action_id == "stab_o2_nasal" || action_id == "stab_o2_nrb" || action_id == "stab_bvm") {
        st.oxygen_on = true;
        if (!check_matching_rule(bp, st, action_id)) {
            int boost = (action_id == "stab_o2_nasal") ? 3 : 6;
            st.vitals.spo2 += boost;
            st.vitals.clamp_physiological();
            add_chart(st, "HEMŞİRE", "Oksijen desteği başlatıldı.", Urgency::Info);
        }
    } else if (action_id == "stab_pads") {
        st.defib_pads = true;
        add_chart(st, "HEMŞİRE", "Sternum + Apeks defibrilatör pedleri göğse yerleştirildi.", Urgency::Info);
    } else if (action_id == "stab_glucose") {
        order_investigation(bp, st, "glukoz");
        return true;
    } else {
        if (!check_matching_rule(bp, st, action_id)) {
            add_chart(st, "HEMŞİRE", "Stabilizasyon işlemi uygulandı.", Urgency::Info);
        }
    }
    return advance_time(bp, st, 1, bp.difficulty == Difficulty::Attending);
}

bool perform_exam(const CaseBlueprint& bp, LiveSimState& st, int sys_idx) {
    if (sys_idx < 0 || sys_idx >= kExamSystemCount) return false;
    st.exam_done[static_cast<size_t>(sys_idx)] = true;
    std::string hdr = std::string(exam_system_code(sys_idx)) + ": " + bp.exam_findings[static_cast<size_t>(sys_idx)];
    add_chart(st, "MUAYENE", hdr, Urgency::Info);
    return advance_time(bp, st, 1, bp.difficulty == Difficulty::Attending);
}

bool order_investigation(const CaseBlueprint& bp, LiveSimState& st, const std::string& inv_id) {
    // Check if already ordered
    for (const auto& o : st.orders) {
        if (o.id == inv_id) {
            if (o.delivered) add_chart(st, "SONUÇ", o.label + " (Tekrar): " + o.result, o.abnormal ? Urgency::Caution : Urgency::Info);
            else add_chart(st, "HEMŞİRE", o.label + " hâlâ çalışılıyor (bekleyin).", Urgency::Info);
            return false;
        }
    }

    // Look up in CaseBlueprint labs first, else fall back to normal reference from kInvestigations!
    PendingOrder ord{};
    ord.id = inv_id;
    bool found_bp = false;
    for (const auto& l : bp.labs) {
        if (l.id == inv_id) {
            ord.label        = l.label;
            ord.result       = l.result;
            ord.ready_at_min = st.elapsed_min + l.delay_min;
            ord.abnormal     = l.abnormal;
            found_bp         = true;
            break;
        }
    }
    if (!found_bp) {
        ord.label = inv_id;
        ord.result = "Normal sınırlarda.";
        ord.ready_at_min = st.elapsed_min + 3;
        for (const auto& d : kInvestigations) {
            if (inv_id == d.id) {
                ord.label        = d.label;
                ord.result       = d.default_normal;
                ord.ready_at_min = st.elapsed_min + d.delay_min;
                break;
            }
        }
    }

    mark_unique(st.actions_taken, inv_id);
    check_matching_rule(bp, st, inv_id);

    if (ord.ready_at_min <= st.elapsed_min) {
        ord.delivered = true;
        st.orders.push_back(ord);
        add_chart(st, "SONUÇ", ord.label + ": " + ord.result, ord.abnormal ? Urgency::Caution : Urgency::Info);
        if (vec_contains(bp.critical_action_ids, inv_id)) mark_unique(st.criticals_hit, inv_id);
    } else {
        ord.delivered = false;
        st.orders.push_back(ord);
        char mb[96];
        std::snprintf(mb, sizeof(mb), "%s istendi (~%d dk sonra sonuçlanacak).", ord.label.c_str(), ord.ready_at_min - st.elapsed_min);
        add_chart(st, "TETKİK", mb, Urgency::Info);
    }
    return advance_time(bp, st, 1, bp.difficulty == Difficulty::Attending);
}

bool perform_intervention(const CaseBlueprint& bp, LiveSimState& st, const std::string& action_id) {
    mark_unique(st.actions_taken, action_id);

    // Handle Defibrillation rescue during VF arrest!
    if (action_id == "proc_defib" && st.vitals.rhythm == RhythmKind::Vfib) {
        st.vitals.rhythm = RhythmKind::SinusTachy;
        st.vitals.hr = 112; st.vitals.sbp = 96; st.vitals.dbp = 60; st.vitals.spo2 = 91; st.vitals.rr = 14; st.vitals.gcs = 9;
        st.vitals.clamp_physiological();
        add_chart(st, "TEDAVİ", "✓ 200 J BİFAZİK ŞOK! ROSC sağlandı — sinüs ritmi ve nabız döndü!", Urgency::Info);
        return advance_time(bp, st, 1, bp.difficulty == Difficulty::Attending);
    }
    if (action_id == "rsi_ket_roc" || action_id == "rsi_eto_suc" || action_id == "rsi_cric") {
        st.intubated = true;
        st.oxygen_on = true;
    }

    if (!check_matching_rule(bp, st, action_id)) {
        const char* lbl = action_id.c_str();
        for (const auto& iv : kInterventions) {
            if (action_id == iv.id) { lbl = iv.label; break; }
        }
        if (vec_contains(bp.critical_action_ids, action_id)) mark_unique(st.criticals_hit, action_id);
        add_chart(st, "TEDAVİ", std::string(lbl) + " uygulandı.", Urgency::Info);
    }
    return advance_time(bp, st, 1, bp.difficulty == Difficulty::Attending);
}

bool call_consult(const CaseBlueprint& bp, LiveSimState& st, const std::string& specialty_name) {
    mark_unique(st.consults_called, specialty_name);
    // Match against case's critical consult tag or correct_consult substring
    std::string ln = lower_ascii(specialty_name);
    std::string cc = lower_ascii(bp.correct_consult);
    bool right_spec = (!cc.empty() && (ln.find(cc.substr(0, std::min<size_t>(5, cc.size()))) != std::string::npos ||
                                       cc.find(ln.substr(0, std::min<size_t>(5, ln.size()))) != std::string::npos));
    for (const auto& cid : bp.critical_action_ids) {
        if (cid.rfind("consult_", 0) == 0 && right_spec) mark_unique(st.criticals_hit, cid);
    }

    if (right_spec) {
        add_chart(st, "KONSÜLT.", specialty_name + ": SBAR alındı, ekibimizle hemen geliyoruz! (" + bp.correct_consult + ")", Urgency::Info);
    } else {
        add_chart(st, "KONSÜLT.", specialty_name + ": Şu anki bulgular bizim branştan çok " + bp.correct_consult + " lehine görünüyor.", Urgency::Caution);
    }
    return advance_time(bp, st, 1, bp.difficulty == Difficulty::Attending);
}

void toggle_differential(LiveSimState& st, const std::string& dx_name) {
    if (dx_name.empty()) return;
    for (size_t i = 0; i < st.differentials.size(); ++i) {
        if (st.differentials[i] == dx_name) {
            st.differentials.erase(st.differentials.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
    if (st.differentials.size() < 8) st.differentials.push_back(dx_name);
}

bool apply_ai_arbiter_json(const CaseBlueprint& bp, LiveSimState& st, const std::string& raw_json, std::string& out_err) {
    json::Value j;
    if (!json::parse_object_tolerant(raw_json, j)) {
        out_err = "AI yanıtı JSON olarak çözülemedi.";
        return false;
    }
    std::string spk   = j.get_clean_str("speaker", "KLİNİK", 16);
    std::string reply = j.get_clean_str("reply", "", 220);
    if (reply.empty()) {
        out_err = "AI boş klinik yanıt döndürdü.";
        return false;
    }

    // Apply bounded physiological deltas (so AI can NEVER produce broken vitals!)
    st.vitals.hr   += std::clamp(j.get_int("d_hr", 0), -60, 60);
    st.vitals.sbp  += std::clamp(j.get_int("d_sbp", 0), -60, 60);
    st.vitals.dbp  += std::clamp(j.get_int("d_dbp", 0), -40, 40);
    st.vitals.spo2 += std::clamp(j.get_int("d_spo2", 0), -25, 20);
    st.vitals.rr   += std::clamp(j.get_int("d_rr", 0), -16, 16);
    st.vitals.gcs  += std::clamp(j.get_int("d_gcs", 0), -8, 8);
    int nr = j.get_int("new_rhythm", -1);
    if (nr >= 0 && nr < kRhythmKindCount) st.vitals.rhythm = static_cast<RhythmKind>(nr);
    st.vitals.clamp_physiological();

    bool harmful   = j.get_bool("is_harmful", false);
    bool crit_hit  = j.get_bool("is_critical_hit", false);
    bool stab      = j.get_bool("stabilizes", false);
    std::string hit_id = j.get_clean_str("critical_id", "", 32);

    if (crit_hit && !hit_id.empty()) mark_unique(st.criticals_hit, hit_id);
    if (stab) {
        st.stabilized    = true;
        st.status_banner = "AI değerlendirmesi: Hasta klinik olarak stabilize oluyor.";
    }
    if (harmful) {
        mark_unique(st.harmful_log, reply);
        add_chart(st, "ALARM", reply, Urgency::Critical);
    } else {
        add_chart(st, spk, reply, crit_hit ? Urgency::Info : Urgency::Caution);
    }

    // If the open-world action generated a rare lab/imaging result, append it permanently to Results tab!
    std::string lab_lbl = j.get_clean_str("lab_label", "", 44);
    std::string lab_res = j.get_clean_str("lab_result", "", 190);
    if (!lab_lbl.empty() && !lab_res.empty()) {
        PendingOrder po{};
        po.id           = "ai_lab_" + std::to_string(st.orders.size() + 1);
        po.label        = lab_lbl;
        po.result       = lab_res;
        po.ready_at_min = st.elapsed_min;
        po.abnormal     = j.get_bool("lab_abnormal", false);
        po.delivered    = true;
        st.orders.push_back(std::move(po));
    }

    advance_time(bp, st, 1, bp.difficulty == Difficulty::Attending);
    return true;
}

void finalize_handoff(const CaseBlueprint& bp, LiveSimState& st, const std::string& chosen_dx, int chosen_dispo) {
    st.finished = true;
    DebriefReport& db = st.debrief;
    db = DebriefReport{};
    db.chosen_dx        = chosen_dx;
    db.chosen_dispo     = chosen_dispo;
    db.patient_survived = (st.vitals.rhythm != RhythmKind::Vfib && st.vitals.rhythm != RhythmKind::Asystole);
    db.harmful_actions  = st.harmful_log;

    // 1. Critical Actions Score (40% weight)
    for (size_t i = 0; i < bp.critical_action_ids.size(); ++i) {
        const std::string& cid = bp.critical_action_ids[i];
        const std::string& lbl = (i < bp.critical_action_labels.size()) ? bp.critical_action_labels[i] : cid;
        if (vec_contains(st.criticals_hit, cid) || vec_contains(st.actions_taken, cid)) db.done_criticals.push_back(lbl);
        else db.missed_criticals.push_back(lbl);
    }
    int tot_c = static_cast<int>(bp.critical_action_ids.size());
    db.critical_score = (tot_c > 0) ? (static_cast<int>(db.done_criticals.size()) * 100) / tot_c : 100;

    // 2. Exam Score (15% weight)
    int ex_cnt = 0;
    for (bool b : st.exam_done) if (b) ++ex_cnt;
    db.exam_score = std::min(100, ex_cnt * 25); // 4+ focused systems = 100%

    // 3. Workup Score (15% weight)
    int ord_cnt = static_cast<int>(st.orders.size());
    int abn_cnt = 0;
    for (const auto& o : st.orders) if (o.abnormal) ++abn_cnt;
    db.workup_score = (ord_cnt == 0) ? 20 : std::clamp(40 + abn_cnt * 30 - std::max(0, ord_cnt - 7) * 8, 20, 100);

    // 4. Safety Score (15% weight)
    db.safety_score = std::max(0, 100 - static_cast<int>(st.harmful_log.size()) * 35);

    // 5. Diagnosis & Disposition Score (15% weight)
    std::string l_chosen = lower_ascii(chosen_dx);
    std::string l_true   = lower_ascii(bp.true_diagnosis);
    bool dx_ok    = (!l_chosen.empty() && (l_chosen == l_true || l_true.find(l_chosen) != std::string::npos || l_chosen.find(l_true.substr(0, std::min<size_t>(8, l_true.size()))) != std::string::npos));
    bool dispo_ok = (chosen_dispo == bp.correct_disposition);
    db.dx_dispo_score = (dx_ok ? 60 : 0) + (dispo_ok ? 40 : 0);

    int raw = (db.critical_score * 40 + db.exam_score * 15 + db.workup_score * 15 +
               db.safety_score * 15 + db.dx_dispo_score * 15) / 100;
    if (!db.patient_survived) raw = std::min(raw, 40);
    db.total_score = std::clamp(raw, 0, 100);

    db.ai_feedback = bp.pathophysiology;
}

bool apply_ai_debrief_json(LiveSimState& st, const std::string& raw_json) {
    json::Value j;
    if (!json::parse_object_tolerant(raw_json, j)) return false;
    std::string fb = j.get_clean_str("feedback", "", 240);
    if (!fb.empty()) {
        st.debrief.ai_feedback = fb;
        return true;
    }
    return false;
}

} // namespace sim
} // namespace medsim3ds
