#pragma once

#include "sim_models.hpp"

#include <sstream>
#include <string>

namespace medsim3ds {
namespace ai {

// 1. Connection Test Ping
inline std::string ping_system_prompt() {
    return "Sen MedSim3DS klinik simulasyon motorusun. Sadece su JSON'u don: {\"ok\":true,\"msg\":\"Gemini API baglantisi basarili!\"}";
}
inline std::string ping_user_prompt() {
    return "Baglanti testi yap.";
}

// 2. Open-World Clinical Arbiter Prompt (Patient chat, Custom Exam, Rare Lab, Custom Med/Order, Consultant!)
inline std::string open_world_system_prompt() {
    return
        "Sen Nintendo 3DS'te calisan gercekci, tibbi olarak %100 tutarli bir Acil Tip ve Klinik Simulasyon hakemisin. "
        "Kullanicinin serbest sorusunu, ozel muayenesini, nadir tetkik istemini, ozel ilac/doz emrini veya konsultan konusmasini "
        "vakanin gizli gercegine ve fizyoloji kurallarina gore degerlendir. "
        "KESINLIKLE sadece gecerli tek bir JSON nesnesi don (markdown yok, emoji yok, Turkce kisa ve net): "
        "{\"speaker\":\"HASTA|MUAYENE|SONUC|TEDAVI|KONSULT.|HEMSIRE\","
        "\"reply\":\"Max 180 karakter gercekci yanit\","
        "\"lab_label\":\"Nadir tetkik istendiyse kisa adi yoksa bos\","
        "\"lab_result\":\"Tetkik sonucu vakayla tutarli sayisal deger yoksa bos\","
        "\"lab_abnormal\":false,"
        "\"d_hr\":0,\"d_sbp\":0,\"d_dbp\":0,\"d_spo2\":0,\"d_rr\":0,\"d_gcs\":0,"
        "\"new_rhythm\":-1,\"is_critical_hit\":false,\"critical_id\":\"\","
        "\"is_harmful\":false,\"stabilizes\":false}. "
        "Ritim kodlari: -1=degismez, 0=NSR, 1=SinTas, 2=SinBrad, 3=AF, 4=SVT, 5=VT, 6=VF, 7=Asistoli, 8=AntSTEMI, 9=InfSTEMI, 10=TamBlok, 11=HiperK, 12=Perikardit, 13=PE.";
}

inline std::string open_world_user_prompt(
    const CaseBlueprint& bp,
    const LiveSimState& st,
    const std::string& context_tag,
    const std::string& user_input
) {
    std::ostringstream os;
    os << "VAKA GERCEGI (Gizli): " << bp.true_diagnosis << " | Patofizyoloji: " << bp.pathophysiology << "\n"
       << "HASTA: " << bp.patient_name << ", " << bp.age << bp.sex << ", " << bp.weight_kg << "kg. "
       << "HPI: " << bp.hx_hpi << " | PMH: " << bp.hx_pmh << " | Ilac: " << bp.hx_meds << " | Alerji: " << bp.hx_allergies << "\n"
       << "SU ANKI VITALLER (Dk " << st.elapsed_min << "): HR=" << st.vitals.hr
       << " TA=" << st.vitals.sbp << "/" << st.vitals.dbp
       << " SpO2=" << st.vitals.spo2 << "% SS=" << st.vitals.rr
       << " Ates=" << st.vitals.temp_c << " GKS=" << st.vitals.gcs
       << " Glukoz=" << st.vitals.glucose << " Ritim=" << rhythm_name_tr(st.vitals.rhythm)
       << " Stabil=" << (st.stabilized ? "Evet" : "Hayir") << "\n"
       << "KRITIK IDLER: ";
    for (const auto& cid : bp.critical_action_ids) os << cid << ",";
    os << "\nBAGLAM: " << context_tag << "\nDOKTORUN KOMUTU: " << user_input;
    return os.str();
}

// 3. Infinite Permanent AI Case Factory Prompt (Generates exact CaseBlueprint JSON!)
inline std::string case_factory_system_prompt() {
    return
        "Sen Full Code Medical Simulation standartlarinda Turkce klinik vaka ureten bir Acil/Dahiliye uzmanisin. "
        "Verilen brans, zorluk ve varsa ozel konuya gore %100 fizyolojik olarak tutarli, gercekci bir yeni hasta vakasi uret. "
        "SADECE gecerli tek bir JSON nesnesi don (markdown/emoji yok!). Zorunlu alanlar:\n"
        "{\"specialty\":0..7,\"difficulty\":0..2,\"title\":\"Kisa baslik\","
        "\"patient_name\":\"Turkce ad soyad\",\"age\":45,\"sex\":\"E|K\",\"height_cm\":172,\"weight_kg\":74,\"code_status\":\"Full Code\","
        "\"ems_report\":\"112 raporu\",\"triage_note\":\"Triyaj hemsire notu (2 cumle)\",\"across_room\":\"Kapidan gorunum\","
        "\"true_diagnosis\":\"Kesin tani\",\"correct_disposition\":0..5,\"correct_consult\":\"Brans adi\","
        "\"pathophysiology\":\"Kisa patofizyoloji\",\"attending_hint\":\"Uzman hekim ipucu\","
        "\"initial_vitals\":{\"hr\":110,\"sbp\":90,\"dbp\":55,\"spo2\":92,\"rr\":24,\"temp_c\":37.2,\"gcs\":14,\"glucose\":110,\"rhythm\":0..13},"
        "\"heart_sound\":0..5,\"lung_sound\":0..5,\"pupil_r_mm\":3,\"pupil_l_mm\":3,\"pupil_r_rx\":true,\"pupil_l_rx\":true,"
        "\"abd_pain\":[0,0,0,0,0,0,0,0,0],\"deteriorate_every_min\":4,\"det_d_sbp\":-8,\"det_d_spo2\":-3,\"det_d_hr\":6,\"det_warning\":\"Uyari\","
        "\"hx_hpi\":\"Oyku\",\"hx_pmh\":\"Ozgecmis\",\"hx_meds\":\"Ilaclar\",\"hx_allergies\":\"Alerji\",\"hx_social\":\"Sosyal\","
        "\"exam_findings\":[\"HEENT\",\"BOYUN\",\"KARD\",\"SOLUN\",\"BATIN\",\"GUS\",\"SIRT\",\"KIS\",\"CILT\",\"NORO\",\"PSIK\"],"
        "\"labs\":[{\"id\":\"ecg12|cbc|bmp|abg|trop|cxr|head_ct|efast|btpa|bhcg|tit|lft\",\"label\":\"Ad\",\"result\":\"Sonuc\",\"delay_min\":0..6,\"abnormal\":true}],"
        "\"critical_action_ids\":[\"med_ns\",\"med_abx\"],\"critical_action_labels\":[\"Aciklama 1\",\"Aciklama 2\"],"
        "\"rules\":[{\"trigger_id\":\"med_ns|med_epi_im|med_abx|med_nitro|med_asa|med_hep|med_tpa|proc_needle|med_nalox|med_atrop|med_insul|med_kcl|med_norepi|med_labet|med_steroid|med_benzo|med_hs3\",\"message\":\"Etki\",\"d_hr\":0,\"d_sbp\":0,\"d_dbp\":0,\"d_spo2\":0,\"d_rr\":0,\"d_gcs\":0,\"new_rhythm\":-1,\"is_critical_hit\":true,\"is_harmful\":false,\"stabilizes\":true}],"
        "\"differential_pool\":[\"Kesin tani\",\"Ayirici 2\",\"Ayirici 3\",\"Ayirici 4\",\"Ayirici 5\"],"
        "\"teaching_points\":[\"Ders 1\",\"Ders 2\",\"Ders 3\"]}. "
        "Dispozisyon: 0=YBU,1=Servis,2=Ameliyathane,3=Anjiyo,4=Gozlem,5=Taburcu.";
}

inline std::string case_factory_user_prompt(
    Specialty spec,
    Difficulty diff,
    const std::string& custom_topic,
    const std::vector<std::string>& existing_titles
) {
    std::ostringstream os;
    os << "Brans: " << specialty_name_tr(spec) << " (" << static_cast<int>(spec) << ")\n"
       << "Zorluk: " << difficulty_name_tr(diff) << " (" << static_cast<int>(diff) << ")\n";
    if (!custom_topic.empty()) os << "Ozel Istek / Konu: " << custom_topic << "\n";
    else os << "Klinik acil veya dahiliye nobeti icin ozgun, yuksek egitici bir vaka uret.\n";
    os << "Su mevcut vakalardan FARKLI yeni bir hastalik/senaryo sec: ";
    size_t lim = std::min<size_t>(existing_titles.size(), 18u);
    for (size_t i = 0; i < lim; ++i) os << existing_titles[i] << (i + 1 < lim ? ", " : "");
    return os.str();
}

// 4. Personalized OSCE Debrief Prompt
inline std::string debrief_system_prompt() {
    return "Sen OSCE klinik egitmenisin. Ogrencinin gercek hamlelerini degerlendirip 2-3 cumlelik yapici Turkce geri bildirim ver. "
           "Sadece JSON don: {\"feedback\":\"Max 220 karakter net klinik degerlendirme\"}";
}

inline std::string debrief_user_prompt(const CaseBlueprint& bp, const LiveSimState& st) {
    std::ostringstream os;
    os << "Vaka: " << bp.true_diagnosis << " | Ogrenci Tanisi: " << st.debrief.chosen_dx
       << " | Puan: " << st.debrief.total_score << "/100 | Yasam: " << (st.debrief.patient_survived ? "Yasadi" : "Arrest") << "\n"
       << "Yapilan kritik: " << st.debrief.done_criticals.size() << ", Kacirilan: " << st.debrief.missed_criticals.size()
       << ", Zararli: " << st.debrief.harmful_actions.size() << "\n"
       << "Son hamleler: ";
    for (size_t i = 0; i < st.actions_taken.size() && i < 12; ++i) os << st.actions_taken[i] << ",";
    return os.str();
}

} // namespace ai
} // namespace medsim3ds
