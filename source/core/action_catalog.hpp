#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace medsim3ds {

struct ActionItem {
    const char* id;
    const char* label;
    const char* sub;
    int         time_min; // Simulated clinical minutes elapsed
};

// Panel 3: STABILIZE (ABCs)
inline constexpr size_t kStabilizeCount = 12;
inline constexpr std::array<ActionItem, kStabilizeCount> kStabilizeActions = {{
    {"stab_monitor",  "Monitör & SpO2 Bağla",       "Canlı EKG + Pletismogram + Otomatik TA", 1},
    {"stab_iv",       "2× Geniş IV Damar Yolu Aç",  "16-18G bilateral antekübital erişim",    1},
    {"stab_io",       "Kemik İçi (IO) Yol Aç",      "IV açılamayan şok/arrestte proks. tibia",1},
    {"stab_o2_nasal", "Nazal Kanül O2 (4 L/dk)",    "Hafif hipoksi / KOAH kontrollü O2",      1},
    {"stab_o2_nrb",   "Rezervuarlı Maske (%100 O2)","15 L/dk yüksek akım (şok/travma/CO)",    1},
    {"stab_bvm",      "Ambu / BVM Pozitif Solutma", "Apne veya solunum depresyonunda",        1},
    {"stab_cpap",     "NIV / CPAP-BiPAP Başlat",    "Akut akciğer ödemi veya KOAH asidozu",   2},
    {"stab_glucose",  "Parmak Ucu Glukoz Ölç",      "Bilinç bozukluğunda 1. dakika zorunlu!", 1},
    {"stab_pads",     "Defibrilatör Pedlerini Tak", "Sternum + Apeks (şok / pacing hazır)",   1},
    {"stab_pos30",    "Başı 30° Yükselt / Dik Oturt","KİBAS veya akut dispne pozisyonu",      1},
    {"stab_collar",   "Servikal Boyunluk Koru",     "Travma hastasında omurga immobiliz.",    1},
    {"stab_temp",     "Aktif Soğutma / Isıtma",     "Sıcak çarpması veya hipotermi desteği",  2}
}};

// Panel 5: INVESTIGATIONS (Bedside, Lab, Imaging)
struct InvDef {
    const char* id;
    const char* label;
    const char* group; // "Yatakbaşı", "Lab", "Görüntü"
    int         delay_min;
    const char* default_normal;
};

inline constexpr size_t kInvestigationCount = 24;
inline constexpr std::array<InvDef, kInvestigationCount> kInvestigations = {{
    {"ecg12",   "12-Derivasyon EKG",          "Yatakbaşı", 0, "Normal sinüs ritmi, ST-T değişikliği yok."},
    {"glukoz",  "Parmak Ucu Glukoz",          "Yatakbaşı", 0, "Kapiller Glukoz: 96 mg/dL (Normal)."},
    {"efast",   "Yatakbaşı eFAST / POCUS",    "Yatakbaşı", 0, "Morison/LUQ/Pelvis sıvı yok, perikard normal, akciğer kayması(+)."},
    {"bhcg",    "İdrar / Serum beta-hCG",     "Yatakbaşı", 1, "beta-hCG: NEGATİF."},
    {"tit",     "Tam İdrar Tetkiki (TİT)",    "Yatakbaşı", 2, "Dansite 1018, lökosit/nitrit/keton/kan negatif."},
    {"cbc",     "Hemogram (Tam Kan)",         "Lab",       3, "Hb 13.8 g/dL, WBC 8.200, PLT 245.000 (Normal)."},
    {"bmp",     "Biyokimya & Elektrolitler",  "Lab",       3, "Na 139, K 4.2, Cl 103, Kr 0.9, BUN 14, Ca 9.3."},
    {"abg",     "Arteriyel Kan Gazı + Laktat","Lab",       2, "pH 7.40, pCO2 40, HCO3 24, PaO2 94, Laktat 1.1."},
    {"trop",    "hs-Troponin I",              "Lab",       3, "hs-Troponin I: 8 ng/L (Normal <19)."},
    {"bnp",     "BNP / NT-proBNP",            "Lab",       3, "BNP: 45 pg/mL (Normal <100)."},
    {"ddimer",  "D-Dimer",                    "Lab",       3, "D-Dimer: 210 ng/mL (Normal <500)."},
    {"coag",    "Koagülasyon (PT/INR/aPTT)",  "Lab",       3, "INR 1.0, aPTT 29 sn, Fibrinojen 310 mg/dL."},
    {"lft",     "KCFT & Lipaz",               "Lab",       3, "AST 24, ALT 26, Bil 0.7, Lipaz 38 U/L (Normal)."},
    {"crp",     "CRP & Prokalsitonin",        "Lab",       3, "CRP 3 mg/L, Prokalsitonin 0.06 ng/mL."},
    {"cult",    "2 Set Kan Kültürü",          "Lab",       2, "2 set kan kültürü alındı (48 saat takip)."},
    {"tox",     "Toksikoloji / COHb / Aset.", "Lab",       4, "Parasetamol/Salisilat negatif, COHb %1.2."},
    {"cxr",     "PA Akciğer Grafisi (PAAC)",  "Görüntü",   3, "Akciğerler açık, KTO <0.50, Pnx/efüzyon yok."},
    {"abdxr",   "Ayakta Direkt Batın (ADBG)", "Görüntü",   3, "Serbest hava ve patolojik hava-sıvı seviyesi yok."},
    {"head_ct", "Kontrastsız Beyin BT",       "Görüntü",   5, "Akut kanama, kitle veya orta hat şifti yok."},
    {"btpa",    "Toraks BTPA (PE Protokol)",  "Görüntü",   6, "Pulmoner arterlerde dolum defekti yok."},
    {"aort_ct", "Aort BT Anjiyografi",        "Görüntü",   6, "Aort çapı normal, intimal flep/diseksiyon yok."},
    {"abd_ct",  "Kontrastlı Batın BT",        "Görüntü",   6, "Solid organlar doğal, serbest sıvı/hava yok."},
    {"c_ct",    "Servikal BT",                "Görüntü",   5, "Servikal vertebralarda kırık/dizilim bozukluğu yok."},
    {"mri",     "Beyin / Omurga MR (DWI)",    "Görüntü",   7, "DWI'da akut enfarkt veya kord basısı yok."}
}};

// Panel 6: INTERVENTIONS (12 Full Code Categories!)
enum class IntervCat : uint8_t {
    Procedures    = 0, // Girişimler
    BloodBank     = 1, // Kan Bankası
    Resuscitation = 2, // Resüsitasyon / Sıvı
    Vasoactive    = 3, // Vazoaktif Ajanlar
    SedAnalgesia  = 4, // Sedasyon / Analjezi
    Cardiac       = 5, // Kardiyak
    Respiratory   = 6, // Solunum
    Intubation    = 7, // Entübasyon / RSI
    Gastro        = 8, // GİS
    Allergy       = 9, // Alerji / Anafilaksi
    PsychNeuro    = 10,// Nöro / Psikiyatri
    AbxAntidote   = 11 // Antibiyotik / Antidot / Diğer
};
inline constexpr int kIntervCatCount = 12;

inline const char* interv_cat_name(IntervCat c) noexcept {
    static constexpr const char* kN[kIntervCatCount] = {
        "Girişimler", "Kan Bankası", "Resüsitasyon", "Vazoaktifler",
        "Sedasyon/Ağrı", "Kardiyak", "Solunum", "Entübasyon",
        "GİS", "Alerji/Anaf.", "Nöro/Psik.", "AB / Antidot"
    };
    return kN[static_cast<uint8_t>(c) % kIntervCatCount];
}

struct IntervDef {
    IntervCat   cat;
    const char* id;
    const char* label;
    const char* dose_sub;
    int         time_min;
};

inline constexpr size_t kInterventionCount = 54;
inline constexpr std::array<IntervDef, kInterventionCount> kInterventions = {{
    // 0: Procedures (8)
    {IntervCat::Procedures, "proc_needle",  "İğne Dekompresyon (14G)",     "4-5. İKA ön/orta aksiller (Tans. Pnx)", 1},
    {IntervCat::Procedures, "proc_ctube",   "Tüp Torakostomi (Göğüs Tüpü)", "Güvenlik üçgeni -> kapalı su altı",     3},
    {IntervCat::Procedures, "proc_cpr",     "Yüksek Kaliteli KPR Başlat",   "100-120/dk, 5-6 cm kesintisiz bası",    1},
    {IntervCat::Procedures, "proc_defib",   "Defibrilasyon 200 J (Asenk.)", "VF / Nabızsız VT -> 200 J Bifazik",     1},
    {IntervCat::Procedures, "proc_sync",    "SYNC Kardiyoversiyon 100 J",   "Anstabil nabızlı SVT/AF/VT",            1},
    {IntervCat::Procedures, "proc_pace",    "Transkutanöz Pacing (70/dk)",  "Semptomatik Mobitz II / Tam AV Blok",   2},
    {IntervCat::Procedures, "proc_pericard","Acil Perikardiyosentez (USG)", "Kardiyak tamponad drenajı",             3},
    {IntervCat::Procedures, "proc_foley",   "Foley / NG Sonda Tak",         "İdrar takibi veya mide dekompresyonu",  2},

    // 1: Blood Bank (3)
    {IntervCat::BloodBank, "bld_prbc",   "2 Ü O Rh(-) Eritrosit (ES)",     "Masif hemoraji acil transfüzyonu",       2},
    {IntervCat::BloodBank, "bld_mtp",    "Masif Transfüzyon (1:1:1)",      "ES : TDP : Trombosit + Kalsiyum",        3},
    {IntervCat::BloodBank, "bld_txa",    "IV Traneksamik Asit (TXA 1 g)",  "Travma / PPK ilk 3 saatte 10 dk IV",     1},

    // 2: Resuscitation / Fluids & Electrolytes (6)
    {IntervCat::Resuscitation, "med_ns",     "IV %0.9 SF Bolus (1000 mL)", "Hipovolemi, sepsis, DKA, Crush!",        2},
    {IntervCat::Resuscitation, "med_rl",     "IV Ringer Laktat (1000 mL)", "Yanık, pankreatit, dengeli kristalloid", 2},
    {IntervCat::Resuscitation, "med_d20",    "IV %20 Dekstroz (100 mL)",   "Hipoglisemi (<60) + gerekirse Tiamin",   1},
    {IntervCat::Resuscitation, "med_kcl",    "IV Potasyum Klorür (20 mEq)","500 mL SF içinde (ASLA puşe değil!)",    2},
    {IntervCat::Resuscitation, "med_cagluk", "IV %10 Ca Glukonat (10 mL)", "Hiperkalemi EKG / KKB / Mg toksisitesi", 1},
    {IntervCat::Resuscitation, "med_nahco3", "IV Sodyum Bikarbonat (100)", "TCA geniş QRS / ağır asidoz / Crush",    1},

    // 3: Vasoactive (4)
    {IntervCat::Vasoactive, "med_norepi", "IV Noradrenalin İnfüzyonu",     "Septik şok 1. seçenek (Hedef MAP ≥65)",  2},
    {IntervCat::Vasoactive, "med_epi_iv", "IV Adrenalin 1 mg (Arrest)",    "Her 3-5 dk VF/Asistoli/PEA arresti",     1},
    {IntervCat::Vasoactive, "med_dobut",  "IV Dobutamin İnfüzyonu",        "Kardiyojenik şok / düşük debi inotrop",  2},
    {IntervCat::Vasoactive, "med_labet",  "IV Labetalol 20 mg",            "Aort diseksiyonu / HT acil / preekl.",   2},

    // 4: Sedation & Analgesia (4)
    {IntervCat::SedAnalgesia, "med_fent",  "IV Fentanil 50 mcg",           "Hipotansif travma/akut batın analjezi",  1},
    {IntervCat::SedAnalgesia, "med_morph", "IV Morfin 4 mg",               "Şiddetli ağrı (RV MI/hipotansifte KAÇ!)",1},
    {IntervCat::SedAnalgesia, "med_parol", "IV Parasetamol 1 g",           "Ateş ve hafif-orta ağrı",                1},
    {IntervCat::SedAnalgesia, "med_nsaid", "IV Deksketoprofen (Arveles)",  "Renal kolik / kas-iskelet ağrısı",       1},

    // 5: Cardiac (7)
    {IntervCat::Cardiac, "med_asa",    "Aspirin 300 mg (Çiğnet!)",         "AKS (STEMI/NSTEMI) ilk 10 dk!",          1},
    {IntervCat::Cardiac, "med_hep",    "IV Heparin 5000 Ü (UFH)",          "AKS / Masif PE / Akut arter oklüzyonu",  1},
    {IntervCat::Cardiac, "med_nitro",  "Nitrogliserin (SL / IV)",          "İskemi / AKÖ (RV MI & SBP<90 YASAK!)",   1},
    {IntervCat::Cardiac, "med_lasix",  "IV Furosemid 40-80 mg",            "Akut akciğer ödemi / KKY konjesyon",     1},
    {IntervCat::Cardiac, "med_amio",   "IV Amiodaron 150-300 mg",          "Dirençli VF/pVT veya stabil VT/AF",      1},
    {IntervCat::Cardiac, "med_adeno",  "IV Adenozin 6 mg Hızlı Puşe",      "Stabil düzenli SVT (AF+WPW YASAK!)",     1},
    {IntervCat::Cardiac, "med_tpa",    "IV Tromboliz (Alteplaz tPA)",      "İlk 4.5s kanamasız inme veya masif PE!", 2},

    // 6: Respiratory (4)
    {IntervCat::Respiratory, "med_salb",   "Salbutamol Nebül 5 mg",        "Astım / KOAH atağı / Hiperkalemi",       2},
    {IntervCat::Respiratory, "med_combi",  "İpratropium + Salbutamol",     "Orta-ağır Astım / KOAH alevlenmesi",     2},
    {IntervCat::Respiratory, "med_steroid","IV Metilprednizolon 80 mg",    "Astım/KOAH/Anafilaksi (Kafa TR YASAK!)", 1},
    {IntervCat::Respiratory, "med_mgso4",  "IV Magnezyum Sülfat 2-4 g",    "Ağır Astım / Torsades / Eklampsi!",      2},

    // 7: Intubation / RSI (3)
    {IntervCat::Intubation, "rsi_ket_roc", "RSI: Ketamin + Roküronyum",    "Şok / Astım / Crush'ta en güvenli RSI!", 2},
    {IntervCat::Intubation, "rsi_eto_suc", "RSI: Etomidat + Süksinilkolin","Hızlı RSI (Hiper-K / Crush / Yanık YASAK!)", 2},
    {IntervCat::Intubation, "rsi_cric",    "Acil Krikotirotomi (Cerrahi)", "Entübe ve ventile edilemeyen hava yolu", 3},

    // 8: Gastrointestinal (3)
    {IntervCat::Gastro, "med_ppi",   "IV Pantoprazol 80 mg Bolus",         "Üst GİS kanaması 1. basamak",            1},
    {IntervCat::Gastro, "med_octr",  "IV Oktreotid 50 mcg + İnf.",         "Siroz özofagus varis kanaması",          1},
    {IntervCat::Gastro, "med_ondan", "IV Ondansetron 4 mg",                "Bulantı ve kusma kontrolü",              1},

    // 9: Allergy / Anaphylaxis (3)
    {IntervCat::Allergy, "med_epi_im", "IM Adrenalin 0.5 mg (Uyluk!)",     "ANAFİLAKSİ TEK BİRİNCİL İLAÇ (1:1000)!", 1},
    {IntervCat::Allergy, "med_avil",   "IV Feniramin (Avil 45.5 mg)",      "Anafilaksi/Ürtiker SEKONDER H1 bloker",  1},
    {IntervCat::Allergy, "med_glucag", "IV Glukagon 3 mg",                 "Beta-blokerli refrakter anafilaksi/BB!", 1},

    // 10: Neuro / Psych (3)
    {IntervCat::PsychNeuro, "med_benzo",  "IV/IM Midazolam / Diazepam",    "Status epileptikus / Kokain / Ajitasyon",1},
    {IntervCat::PsychNeuro, "med_keppra", "IV Levetirasetam 3 g",          "2. basamak Status Epileptikus",          2},
    {IntervCat::PsychNeuro, "med_hs3",    "IV %3 Hipertonik NaCl / Mann.", "KİBAS / Unkal herniyasyon / Ağır hipoNa",2},

    // 11: Antibiotics, Metabolic & Antidotes (6)
    {IntervCat::AbxAntidote, "med_abx",    "Geniş IV AB (Seftri.+Vanko/Tazo)", "Sepsis / Menenjit ilk 1 saat!",     2},
    {IntervCat::AbxAntidote, "med_insul",  "IV Regüler İnsülin İnfüzyonu",     "DKA (K+>3.3 ŞART!) / Hiperkalemi",  1},
    {IntervCat::AbxAntidote, "med_nalox",  "IV/IM Nalokson 0.4 mg",            "Opioid solunum depresyonu antidotu!",1},
    {IntervCat::AbxAntidote, "med_atrop",  "IV Atropin 2 mg (Tekrarlayan)",    "Organofosfat bronkore / Bradikardi!",1},
    {IntervCat::AbxAntidote, "med_pam",    "IV Pralidoksim (PAM 1 g)",         "Organofosfat nikotinik reaktivatör", 2},
    {IntervCat::AbxAntidote, "med_nac",    "IV N-Asetilsistein (NAC)",         "Parasetamol zehirlenmesi antidotu!", 2}
}};

// Panel 7: 12 Specialty Consultations (Full Code Communicate Tab!)
inline constexpr size_t kConsultCount = 12;
inline constexpr std::array<const char*, kConsultCount> kConsultSpecialties = {{
    "Kardiyoloji / Anjiyo Lab",
    "Genel Cerrahi",
    "Beyin Cerrahisi",
    "Nöroloji / İnme Ekibi",
    "Yoğun Bakım (YBÜ)",
    "Kadın Doğum (K.Doğum)",
    "Göğüs Cerrahisi",
    "Enfeksiyon Hastalıkları",
    "Gastroenteroloji / Endoskopi",
    "Endokrinoloji / Nefroloji",
    "Pediatri / KBB",
    "Toksikoloji / Zehir Danışma"
}};

} // namespace medsim3ds
