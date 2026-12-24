#pragma once

#include "sim_models.hpp"

#include <vector>

namespace medsim3ds {
namespace builtin {

inline std::vector<CaseBlueprint> build_builtin_cases() {
    std::vector<CaseBlueprint> list;
    list.reserve(12);

    // ==================== CASE 1: INFERIOR + RV STEMI (Nitroglycerin Trap!) ====================
    {
        CaseBlueprint c{};
        c.id = "case_001"; c.is_ai_generated = false;
        c.specialty = Specialty::Cardiology; c.difficulty = Difficulty::Intern;
        c.title = "Kar Kürerken Göğüs Ağrısı";
        c.patient_name = "Meryem Kaya"; c.age = 57; c.sex = "K"; c.height_cm = 164; c.weight_kg = 62; c.code_status = "Full Code";
        c.ems_report = "Hasta yakınıyla ayaktan acile başvurdu.";
        c.triage_note = "57K, 1 saat önce kar kürerken başlayan 6/10 göğüs ağrısı. Triyajda 1 kez kustu. Soluk ve soğuk terli. Triyaj EKG çekildi, değerlendirme bekliyor.";
        c.across_room = "Soluk, soğuk terli, göğsünü tutuyor, hafif baş dönmesi var.";
        c.true_diagnosis = "İnferior + Sağ Ventrikül STEMI";
        c.correct_disposition = 3; // Kateter Lab!
        c.correct_consult = "Kardiyoloji / Anjiyo Lab";
        c.pathophysiology = "Proksimal RCA tıkanıklığı hem inferior duvarı hem sağ ventrikülü etkiler; RV önyük bağımlıdır, Nitrat derin hipotansiyon yapar!";
        c.attending_hint = "Hemen 12-Der EKG'ye bak, juguler venleri muayene et ve nitrat vermeden önce RV MI'yı düşün!";
        c.initial_vitals = {54, 92, 58, 95, 20, 36.6f, 15, 118, RhythmKind::StemiInf};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.deteriorate_every_min = 5; c.det_d_sbp = -8; c.det_d_spo2 = -1; c.det_d_hr = -4;
        c.det_warning = "Hastanın tansiyonu düşüyor ve baş dönmesi artıyor (RV yetmezliği)!";
        c.hx_hpi = "1 saattir göğüs ortasında baskı tarzı ağrı, çeneye vuruyor, terleme ve bulantı eşlik etti.";
        c.hx_pmh = "Hipertansiyon (5 yıl), hiperlipidemi.";
        c.hx_meds = "Amlodipin 5 mg 1x1.";
        c.hx_allergies = "Bilinen ilaç alerjisi yok.";
        c.hx_social = "20 paket-yıl sigara öyküsü.";
        c.exam_findings = {
            "Mukozalar soluk, pupiller izokorik 3 mm, ışık refleksi +/+.",
            "Trakea orta hatta; Juguler Venöz Dolgunluk (JVD) BELİRGİN ARTMIŞ!",
            "Bradikardik (54/dk), düzenli, ek üfürüm/galo yok.",
            "Her iki akciğer bazalleri tamamen TEMİZ, ral/wheezing yok!",
            "Batın yumuşak, hassasiyet/defans yok.",
            "Özellik yok.",
            "Sırt temiz, CVA negatif.",
            "Ekstremiteler soğuk, kapiller dolum 3 sn, ödem yok.",
            "Soluk, soğuk terli (diyaforetik).",
            "GKS 15, fokal nörolojik defisit yok.",
            "Anksiyöz ama koopere."
        };
        c.labs = {
            {"ecg12", "12-Derivasyon EKG", "DII, DIII (DIII>DII!), aVF'de +3 mm ST↑ + aVL'de resiprokal ST↓ + V4R'da +2 mm ST↑!", 0, true},
            {"trop",  "hs-Troponin I", "hs-Troponin I: 420 ng/L (BELİRGİN YÜKSEK!).", 3, true},
            {"cbc",   "Hemogram", "Hb 13.1, WBC 10.400, PLT 240.000.", 3, false},
            {"bmp",   "Biyokimya", "Na 138, K 4.1, Kr 1.0, Glukoz 118.", 3, false},
            {"cxr",   "PA Akciğer Grafisi", "Akciğer parankimi tamamen temiz, mediastinal genişleme yok.", 3, false}
        };
        c.critical_action_ids    = {"ecg12", "med_asa", "med_hep", "med_ns", "consult_kardiyoloji"};
        c.critical_action_labels = {"12-Der EKG İncele", "Aspirin 300 mg Çiğnet", "IV Heparin Ver", "IV %0.9 SF Sıvı (RV Önyük!)", "Kardiyoloji / Primer PKG Çağır"};
        c.rules = {
            {"med_ns",    "✓ RV önyükü desteklendi: Tansiyon toparlıyor!", 6, 18, 10, 1, -2, 0, -1, true, false, true},
            {"med_asa",   "✓ Aspirin 300 mg çiğnetildi (antiagregan etki başladı).", 0, 0, 0, 0, 0, 0, -1, true, false, false},
            {"med_hep",   "✓ IV UFH Heparin 5000 Ü uygulandı.", 0, 0, 0, 0, 0, 0, -1, true, false, false},
            {"med_nitro", "✕ KRİTİK HATA! RV MI hastasına Nitrat verildi -> Önyük çöktü, derin ŞOK!", 18, -36, -20, -4, 6, -2, -1, false, true, false},
            {"med_morph", "✕ HATA! RV MI'da Morfin venodilatasyonla hipotansiyonu derinleştirdi!", 10, -22, -12, -2, 2, -1, -1, false, true, false},
            {"med_lasix", "✕ HATA! Temiz akciğerli RV MI'da Furosemid önyükü düşürüp şoku ağırlaştırdı!", 12, -24, -14, -2, 2, 0, -1, false, true, false}
        };
        c.differential_pool = {"İnferior + Sağ Ventrikül STEMI", "Aort Diseksiyonu", "Pulmoner Emboli", "Akut Perikardit", "Kas-İskelet Ağrısı"};
        c.teaching_points[0] = "İnferior STEMI (DIII > DII) + JVD + Temiz Akciğer = Sağ Ventrikül MI (V4R çek!).";
        c.teaching_points[1] = "RV MI önyük bağımlıdır: Nitrat, Morfin ve Diüretik YASAKTIR -> %0.9 SF ile önyükü koru!";
        c.teaching_points[2] = "Kesin tedavi Kapı-Balon <90 dk içinde Primer PKG (Kateter Laboratuvarı)!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 2: SEVERE ANAPHYLAXIS ====================
    {
        CaseBlueprint c{};
        c.id = "case_002"; c.is_ai_generated = false;
        c.specialty = Specialty::Emergency; c.difficulty = Difficulty::Student;
        c.title = "Restoranda Ani Nefes Darlığı";
        c.patient_name = "Zeynep Arslan"; c.age = 28; c.sex = "K"; c.height_cm = 166; c.weight_kg = 58; c.code_status = "Full Code";
        c.ems_report = "112: Restoranda fıstıklı tatlı yedikten 10 dk sonra boğazında şişme ve baygınlık.";
        c.triage_note = "28K, yaygın kızarık kabartılar, dudakta ödem, ses kısıklığı ve nefes darlığı! TA 76/44, SpO2 %87!";
        c.across_room = "Ajite, dudakları şiş, inspiratuar stridor duyuluyor, gövdede yaygın ürtiker!";
        c.true_diagnosis = "Anafilaktik Şok";
        c.correct_disposition = 4; // Acil Gözlem (4-8 saat bifazik izlem)
        c.correct_consult = "Yoğun Bakım (YBÜ)";
        c.pathophysiology = "IgE aracılı mast hücre degranülasyonu: Histamin/triptaz fırtınasıyla yaygın vazodilatasyon, bronkospazm ve laringeal ödem!";
        c.attending_hint = "Anafilaksi klinik tanıdır — hiçbir laboratuvar veya antihistaminik beklemeden İLK SANİYEDE IM Adrenalin yap!";
        c.initial_vitals = {138, 76, 44, 87, 28, 36.7f, 14, 102, RhythmKind::SinusTachy};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::InspStridor;
        c.deteriorate_every_min = 3; c.det_d_sbp = -10; c.det_d_spo2 = -5; c.det_d_hr = 10;
        c.det_warning = "ALARM! Stridor şiddetleniyor, SpO2 hızla düşüyor — hava yolu kapanıyor!";
        c.hx_hpi = "Tatlıyı yedikten dakikalar sonra kaşıntı, boğazda düğümlenme, hırıltı ve baş dönmesi başladı.";
        c.hx_pmh = "Çocuklukta hafif alerjik rinit.";
        c.hx_meds = "Yok.";
        c.hx_allergies = "Yer fıstığı şüphesi.";
        c.hx_social = "Sigara/alkol yok.";
        c.exam_findings = {
            "Dudaklarda ve uvulada belirgin anjiyoödem, ses boğuk.",
            "Trakea orta hatta, boyunda belirgin inspiratuar stridor.",
            "Taşikardik (138/dk), nabızlar filiform, üfürüm yok.",
            "İnspiratuar stridor + yaygın ekspiratuar wheezing!",
            "Batın hafif kramp tarzı hassas, defans yok.",
            "Normal.",
            "Sırtta yaygın ürtikeryal plaklar.",
            "Kapiller dolum 3.5 sn.",
            "Tüm gövde ve yüzde yaygın kızarık kaşıntılı ürtiker!",
            "GKS 14, konfüze/huzursuz.",
            "Yoğun ölüm korkusu (sense of impending doom)."
        };
        c.labs = {
            {"ecg12", "12-Derivasyon EKG", "Sinüs taşikardisi (138/dk), iskemi yok.", 0, false},
            {"abg",   "Arteriyel Kan Gazı", "pH 7.33, pCO2 34, PaO2 62, Laktat 3.4 (Hipoksemi + hipoperfüzyon).", 2, true}
        };
        c.critical_action_ids    = {"med_epi_im", "stab_o2_nrb", "med_ns", "med_steroid"};
        c.critical_action_labels = {"IM Adrenalin 0.5 mg (Uyluk!)", "Yüksek Akım %100 O2", "Hızlı IV %0.9 SF Bolus", "Sekonder Steroid / H1"};
        c.rules = {
            {"med_epi_im",  "✓ HAYAT KURTARICI! IM Adrenalin (Vastus Lateralis) sonrası stridor ve TA hızla düzeliyor!", -28, 34, 20, 9, -8, 1, 0, true, false, true},
            {"stab_o2_nrb", "✓ %100 Rezervuarlı O2 ile satürasyon toparlıyor.", -4, 0, 0, 6, -2, 0, -1, true, false, false},
            {"med_ns",      "✓ 1000 mL %0.9 SF bolus vazoplejik şoku toparladı!", -10, 16, 10, 1, -2, 0, -1, true, false, false},
            {"med_steroid", "✓ IV Metilprednizolon eklendi (bifazik reaksiyon koruması).", 0, 0, 0, 0, 0, 0, -1, true, false, false},
            {"med_avil",    "Feniramin verildi — ancak TEK BAŞINA anafilaksiyi durdurmaz!", 0, -4, -2, 0, 0, 0, -1, false, false, false},
            {"med_epi_iv",  "✕ DİKKAT! Nabızlı anafilakside 1 mg IV puşe Adrenalin hipertansif kriz ve VT tetikledi!", 52, 70, 40, -2, 4, -2, 5, false, true, false}
        };
        c.differential_pool = {"Anafilaktik Şok", "Akut Astım Atağı", "Panik Atak", "Kardiyojenik Şok", "ACEi Anjiyoödemi"};
        c.teaching_points[0] = "Anafilakside TEK birincil ilaç 1:1000 IM Adrenalindir (0.3-0.5 mg uyluk dış yan) — asla geciktirme!";
        c.teaching_points[1] = "Antihistaminik ve steroidler SEKONDER tedavilerdir, Adrenalin yerine geçmezler!";
        c.teaching_points[2] = "Bifazik reaksiyon riski için en az 4-8 saat gözlemle ve taburcuda oto-enjektör reçete et!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 3: TENSION PNEUMOTHORAX (Trauma) ====================
    {
        CaseBlueprint c{};
        c.id = "case_003"; c.is_ai_generated = false;
        c.specialty = Specialty::Trauma; c.difficulty = Difficulty::Intern;
        c.title = "Motosiklet Kazası & Şok";
        c.patient_name = "Kerem Demir"; c.age = 31; c.sex = "E"; c.height_cm = 179; c.weight_kg = 78; c.code_status = "Full Code";
        c.ems_report = "112: 60 km/s motosiklet kazası, sol göğüs yanına darbe. Servikal boyunlukla getirildi.";
        c.triage_note = "31E, şiddetli sol göğüs ağrısı ve ağır nefes darlığı! TA 74/46, HR 136, SpO2 %81!";
        c.across_room = "Siyanotik, terli, sol hemitoraks solunuma katılmıyor, boyun venleri şiş!";
        c.true_diagnosis = "Sol Tansiyon Pnömotoraks";
        c.correct_disposition = 0; // YBÜ
        c.correct_consult = "Göğüs Cerrahisi";
        c.pathophysiology = "Tek yönlü valf mekanizmasıyla plevrada biriken hava mediasten ve vena kavayı karşıya itip obstrüktif şok yapar!";
        c.attending_hint = "Tansiyon Pnömotoraks KLİNİK tanıdır — asla röntgen bekleyip zaman kaybetme, derhal iğne dekompresyon yap!";
        c.initial_vitals = {136, 74, 46, 81, 32, 36.4f, 13, 128, RhythmKind::SinusTachy};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::LeftAbsentPnx;
        c.deteriorate_every_min = 3; c.det_d_sbp = -12; c.det_d_spo2 = -6; c.det_d_hr = 10;
        c.det_warning = "KRİTİK! Obstrüktif şok derinleşiyor — derhal sol toraksı dekomprese et!";
        c.hx_hpi = "Sol göğsüm çok ağrıyor, hiç nefes alamıyorum...";
        c.hx_pmh = "Yok."; c.hx_meds = "Yok."; c.hx_allergies = "Yok."; c.hx_social = "Aktif sporcu.";
        c.exam_findings = {
            "Dudaklarda santral siyanoz, pupiller 3 mm izokorik.",
            "Trakea SAĞA DEVİYE, belirgin JVD! Boyunluk yerinde.",
            "Taşikardik (136/dk), kalp tepe atımı sağa kaymış.",
            "SOL AKCİĞERDE SOLUNUM SESİ TAMAMEN YOK + perküsyonda HİPERSONORİTE! Sağ normal.",
            "Batın yumuşak, hassasiyet yok.",
            "Meada kan yok, pelvis stabil.",
            "Log-roll: Omurga hassasiyeti yok, sol lateralde ekimoz.",
            "Sol 4-6. kostalarda krepitasyon, periferik nabızlar zayıf.",
            "Soğuk, soluk, cilt altı amfizem sol göğüste.",
            "GKS 13, hipoksik ajitasyon.",
            "Korkulu."
        };
        c.labs = {
            {"efast", "eFAST / Toraks USG", "Sol göğüste Plevral Kayma YOK (Barkod işareti = Pnömotoraks!). Batın serbest sıvı yok.", 0, true},
            {"cxr",   "PA Akciğer Grafisi", "DİKKAT: Grafi bekleme zaman kaybettirdi! Dev sol Pnömotoraks + mediastinal şift!", 3, true},
            {"abg",   "Arteriyel Kan Gazı", "pH 7.28, PaO2 52, pCO2 48, Laktat 4.4.", 2, true}
        };
        c.critical_action_ids    = {"proc_needle", "proc_ctube", "stab_o2_nrb", "stab_iv"};
        c.critical_action_labels = {"Acil İğne Dekompresyonu", "Tüp Torakostomi (Göğüs Tüpü)", "%100 O2 Desteği", "2× Geniş IV Damar Yolu"};
        c.rules = {
            {"proc_needle", "✓ TISSSS! Yüksek basınçlı hava boşaldı — TA ve SpO2 anında yükseliyor! Şimdi göğüs tüpü tak!", -26, 36, 20, 12, -10, 2, 0, true, false, true},
            {"proc_ctube",  "✓ Sol 5. İKA güvenlik üçgeninden göğüs tüpü takıldı, su altında hava çıkışı ve tam ekspansiyon!", -8, 10, 6, 5, -4, 0, 0, true, false, true},
            {"stab_o2_nrb", "✓ %100 Rezervuarlı O2 bağlandı.", -2, 0, 0, 4, -1, 0, -1, true, false, false},
            {"stab_iv",     "✓ 2 adet 16G IV damar yolu açıldı.", 0, 0, 0, 0, 0, 0, -1, true, false, false},
            {"stab_cpap",   "✕ HATA! Drenaj yapmadan pozitif basınç (CPAP) tansiyon pnömotoraksı hızla büyüttü!", 18, -22, -12, -8, 6, -2, -1, false, true, false}
        };
        c.differential_pool = {"Sol Tansiyon Pnömotoraks", "Masif Hemotoraks", "Kardiyak Tamponad", "Yelken Göğüs", "Aort Rüptürü"};
        c.teaching_points[0] = "Tansiyon Pnömotoraks klinik tanıdır: Tek taraflı ses kaybı + hipersonorite + şok -> Grafi BEKLEME!";
        c.teaching_points[1] = "İğne dekompresyon (4-5. İKA ön/orta aksiller veya 2. İKA MKL) sonrası mutlaka Tüp Torakostomi tak!";
        c.teaching_points[2] = "Drenaj yapılmamış pnömotoraksta pozitif basınçlı ventilasyon (CPAP/BVM) şoku hızla ağırlaştırır!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 4: DKA WITH K+ 2.9 (Insulin-Before-K Trap!) ====================
    {
        CaseBlueprint c{};
        c.id = "case_004"; c.is_ai_generated = false;
        c.specialty = Specialty::Internal; c.difficulty = Difficulty::Intern;
        c.title = "Bulantı, Derin Solunum & Bilinç Bulan.";
        c.patient_name = "Emre Şahin"; c.age = 24; c.sex = "E"; c.height_cm = 177; c.weight_kg = 68; c.code_status = "Full Code";
        c.ems_report = "112: Evde 2 gündür kusma, aşırı su içme ve giderek uykuya meyil.";
        c.triage_note = "24E, Tip 1 DM (3 gündür insülinini yapmamış). Nefeste aseton kokusu, derin hızlı solunum! Glukoz: HI (>500)!";
        c.across_room = "Dehidrate, Kussmaul derin hızlı solunum, uykuya meyilli.";
        c.true_diagnosis = "Diyabetik Ketoasidoz (DKA) + Hipokalemi";
        c.correct_disposition = 0; // YBÜ
        c.correct_consult = "Endokrinoloji / Nefroloji";
        c.pathophysiology = "İnsülin eksikliği -> Yüksek AG ketoasidoz ve ozmotik diürez; K+ <3.3 mEq/L iken insülin başlanırsa K+ hücreye girip ölümcül VF yapar!";
        c.attending_hint = "Sıvıya hemen başla ama İNSÜLİN vermeden önce mutlaka BİYOKİMYA/POTASYUM (K+) düzeyini gör!";
        c.initial_vitals = {124, 94, 58, 97, 30, 37.2f, 13, 540, RhythmKind::SinusTachy};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.deteriorate_every_min = 5; c.det_d_sbp = -6; c.det_d_spo2 = -1; c.det_d_hr = 6;
        c.det_warning = "Dehidratasyon ve asidoz derinleşiyor!";
        c.hx_hpi = "2 gündür kusuyor, karın ağrısı ve çok idrara çıkma var; insülin kalemim bittiği için yapmadım.";
        c.hx_pmh = "Tip 1 Diyabet (10 yıl)."; c.hx_meds = "İnsülin Glargin + Aspart (3 gündür aksamış).";
        c.hx_allergies = "Yok."; c.hx_social = "Üniversite öğrencisi.";
        c.exam_findings = {
            "Ağız mukozası ileri derecede KURU, nefeste meyvemsi aseton kokusu!",
            "Boyun venleri çökük (hipovolemi).",
            "Taşikardik (124/dk), düzenli.",
            "Akciğerler temiz ama derin hızlı KUSSMAUL solunumu (30/dk)!",
            "Yaygın hafif epigastrik hassasiyet, defans/rebound yok.",
            "Normal.",
            "CVA negatif.",
            "Kapiller dolum 3 sn, turgor azalmış.",
            "Kuru, sıcak.",
            "GKS 13 (uykuya meyilli, uyandırılınca kısa yanıt).",
            "Letarjik."
        };
        c.labs = {
            {"glukoz", "Parmak Ucu Glukoz", "Kapiller Glukoz: 540 mg/dL (KRİTİK HİPERGLİSEMİ!).", 0, true},
            {"abg",    "Arteriyel Kan Gazı", "pH 7.12, pCO2 20, HCO3 7, AG 29 (Ağır Yüksek AG Met. Asidoz!).", 2, true},
            {"bmp",    "Biyokimya & Elektrolitler", "Na 130 (Düz: 137), K+ 2.9 mEq/L (HİPOKALEMİ!!), Cl 94, Kr 1.5, Glukoz 540!", 3, true},
            {"tit",    "Tam İdrar Tetkiki", "Glukoz ++++, Keton ++++ (Belirgin Ketonüri!).", 2, true},
            {"ecg12",  "12-Derivasyon EKG", "Sinüs taşikardisi (124/dk), düz T dalgaları ve belirgin U dalgası (Hipokalemi!).", 0, true}
        };
        c.critical_action_ids    = {"med_ns", "bmp", "abg", "med_kcl", "med_insul"};
        c.critical_action_labels = {"IV %0.9 SF Resüsitasyonu", "Potasyum (K+) Kontrol Et", "AKG / Asidoz Doğrula", "ÖNCE IV Potasyum (KCl) Ver!", "Sonra IV Regüler İnsülin"};
        c.rules = {
            {"med_ns",    "✓ 1000 mL %0.9 SF ile volüm açığı toparlıyor, taşikardi azaldı!", -12, 14, 8, 1, -2, 1, -1, true, false, false},
            {"med_kcl",   "✓ IV KCl (500 mL SF içinde) başlandı -> K+ 3.6 mEq/L yükseldi, artık İnsülin güvenli!", -4, 4, 2, 0, 0, 0, -1, true, false, false},
            {"med_insul", "✓ IV Regüler İnsülin infüzyonu (0.1 Ü/kg/sa) ketoasidozu kapatıyor!", -10, 6, 4, 0, -6, 1, 0, true, false, true},
            {"med_nahco3","✕ DİKKAT! pH >6.9 iken rutin NaHCO3 hipokalemiyi ve beyin ödemini kötüleştirir!", 8, -4, -2, 0, 2, -1, -1, false, true, false}
        };
        c.differential_pool = {"Diyabetik Ketoasidoz (DKA) + Hipokalemi", "Hiperozmolar Hiperglisemik Durum (HHS)", "Sepsis", "Akut Pankreatit", "Salisilat Zehirlenmesi"};
        c.teaching_points[0] = "DKA'da İLK tedavi daima %0.9 SF sıvı resüsitasyonudur (ilk 1 saatte 1 L)!";
        c.teaching_points[1] = "ALTIN KURAL: K+ <3.3 mEq/L iken İNSÜLİN BAŞLAMA! Önce IV KCl ile K+'yı >3.3'e çıkar (yoksa ölümcül VF!).";
        c.teaching_points[2] = "pH ≥6.9-7.0 ise rutin NaHCO3 verilmez; Anyon Açığı kapanana dek insüline (%5 Dekstroz ekleyerek) devam et!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 5: ACUTE ISCHEMIC STROKE (Left MCA — tPA Window!) ====================
    {
        CaseBlueprint c{};
        c.id = "case_005"; c.is_ai_generated = false;
        c.specialty = Specialty::Neurology; c.difficulty = Difficulty::Intern;
        c.title = "Ani Konuşma Bozukluğu & Sağ Felç";
        c.patient_name = "Ahmet Yıldız"; c.age = 66; c.sex = "E"; c.height_cm = 174; c.weight_kg = 80; c.code_status = "Full Code";
        c.ems_report = "112 İnme Kodu: 90 dakika önce kahvaltıda aniden sağ kolu tutmamış ve konuşması bozulmuş.";
        c.triage_note = "66E, son sağlıklı görülme 90 dk önce! Sağ fasiyal paralizi (alın korunmuş), sağ kol 1/5, afazi! TA 172/94!";
        c.across_room = "Uyanık ama konuşamıyor, sağ kol gevşek, bakış sola deviye!";
        c.true_diagnosis = "Akut İskemik İnme (Sol MCA)";
        c.correct_disposition = 0; // YBÜ / İnme Ünitesi
        c.correct_consult = "Nöroloji / İnme Ekibi";
        c.pathophysiology = "Sol MCA tıkanıklığı: Kontralateral yüz/kol felci + dominant hemisfer afazisi. İlk 4.5 saatte kanamasız BT sonrası IV tPA hayat kurtarır!";
        c.attending_hint = "Önce parmak ucu glukozla hipoglisemiyi dışla, acil kontrastsız Beyin BT çek, kanama yoksa tPA (TA <185/110 zaten uygun!)!";
        c.initial_vitals = {96, 172, 94, 96, 18, 36.8f, 12, 114, RhythmKind::AtrialFib};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.deteriorate_every_min = 6; c.det_d_sbp = 6; c.det_d_spo2 = -1; c.det_d_hr = 4;
        c.det_warning = "Zaman = Beyin! Her geçen dakika 1.9 milyon nöron kaybediliyor!";
        c.hx_hpi = "Eşi anlatıyor: 90 dk önce çay bardağını düşürdü, konuşamadı. Antikoagülan kullanmıyor, yeni ameliyat/kanama yok.";
        c.hx_pmh = "Atriyal Fibrilasyon (ilaç kullanmamış!), Hipertansiyon.";
        c.hx_meds = "Düzenli ilaç almıyor (antikoagülan YOK!)."; c.hx_allergies = "Yok."; c.hx_social = "Emekli öğretmen.";
        c.exam_findings = {
            "Pupiller 3 mm izokorik, ışık refleksi +/+, bakış sola tercihli.",
            "Karotiste üfürüm yok, boyun yumuşak.",
            "Düzensiz ritim (AF ~96/dk), ek ses yok.",
            "Akciğerler temiz.",
            "Batın yumuşak.",
            "Normal.", "Normal.", "Nabızlar bilateral açık.", "Normal.",
            "GKS 12 (E4 V2 M6), sağ alt yüz felci (santral CN VII), sağ kol 1/5, sağ bacak 3/5, Babinski sağ (+), ekspresif afazi!",
            "Koopere olmaya çalışıyor ama afazik."
        };
        c.labs = {
            {"glukoz",  "Parmak Ucu Glukoz", "Kapiller Glukoz: 114 mg/dL (Hipoglisemi dışlandı!).", 0, false},
            {"head_ct", "Kontrastsız Beyin BT", "AKUT KANAMA YOK! Sol MCA'da hafif hiperdens arter işareti (tPA'ya UYGUN!).", 4, true},
            {"ecg12",   "12-Derivasyon EKG", "Atriyal Fibrilasyon (96/dk), akut iskemi yok.", 0, true},
            {"coag",    "Koagülasyon", "INR 1.0, Trombosit 220.000 (Trombolize engel yok!).", 3, false}
        };
        c.critical_action_ids    = {"glukoz", "head_ct", "med_tpa", "consult_noroloji"};
        c.critical_action_labels = {"Parmak Ucu Glukoz Bak", "Acil Kontrastsız Beyin BT", "IV Tromboliz (Alteplaz tPA)", "Nöroloji / İnme Ekibi Çağır"};
        c.rules = {
            {"med_tpa",   "✓ IV Alteplaz (tPA) 90. dk'da başlandı! Sağ kolda hareket dönmeye başlıyor!", -6, -8, -4, 1, -2, 2, -1, true, false, true},
            {"med_labet", "✕ DİKKAT! TA zaten <185/110 iken agresif düşürmek iskemik penumbrayı bozar!", -6, -42, -24, 0, 0, -2, -1, false, true, false},
            {"med_hep",   "✕ HATA! tPA öncesi / akut iskemik inmede acil IV Heparin hemorajik dönüşüm riskini artırır!", 0, 0, 0, 0, 0, -1, -1, false, true, false}
        };
        c.differential_pool = {"Akut İskemik İnme (Sol MCA)", "İntraserebral Hemoraji", "Hipoglisemi", "Todd Paralizisi (Postiktal)", "Subdural Hematom"};
        c.teaching_points[0] = "İnme kodunda 1. dakika: Parmak ucu glukoz (taklitçiyi dışla!) + Son sağlıklı saat + Acil Kontrastsız BT!";
        c.teaching_points[1] = "Kontrastsız BT'de kanama yoksa ve <4.5 saatte TA <185/110 ise IV Tromboliz (tPA) uygula!";
        c.teaching_points[2] = "Tromboliz eşiğinin (<185/110) altındaki tansiyonu agresif düşürme — iskemik penumbrayı koru!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 6: OPIOID OVERDOSE ====================
    {
        CaseBlueprint c{};
        c.id = "case_006"; c.is_ai_generated = false;
        c.specialty = Specialty::Toxicology; c.difficulty = Difficulty::Student;
        c.title = "Parkta Bilinçsiz Bulunan Genç";
        c.patient_name = "Can Öztürk"; c.age = 29; c.sex = "E"; c.height_cm = 176; c.weight_kg = 70; c.code_status = "Full Code";
        c.ems_report = "112: Park bankında yanıtsız, morarmış halde bulundu. Yanında boş enjektör varmış.";
        c.triage_note = "29E, GKS 5, solunum 5/dk yüzeyel, SpO2 %78, pupiller 1 mm toplu iğne!";
        c.across_room = "Siyanotik, ağrılı uyarana minimal yanıt, çok yavaş yüzeyel solunum (5/dk)!";
        c.true_diagnosis = "Akut Opioid Zehirlenmesi";
        c.correct_disposition = 4; // Acil Gözlem (Rebound apne takibi 4 saat!)
        c.correct_consult = "Toksikoloji / Zehir Danışma";
        c.pathophysiology = "Mü-opioid reseptör aşırı uyarısı medüller solunum merkezini baskılayıp hipoventilasyon, hiperkapni ve hipoksik arreste yol açar!";
        c.attending_hint = "Önce BVM ile solut + Glukoz bak, ardından IV/IM Nalokson ile solunumu geri döndür!";
        c.initial_vitals = {56, 98, 60, 78, 5, 36.1f, 5, 88, RhythmKind::SinusBrady};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.pupil_r_mm = 1; c.pupil_l_mm = 1;
        c.deteriorate_every_min = 3; c.det_d_sbp = -8; c.det_d_spo2 = -8; c.det_d_hr = -6;
        c.det_warning = "KRİTİK APNE! Solunum 3/dk'ya düştü — hemen BVM + Nalokson ver!";
        c.hx_hpi = "Hasta şu an konuşamıyor (GKS 5); 112 yanından enjektör bulmuş.";
        c.hx_pmh = "Bilinmiyor."; c.hx_meds = "Bilinmiyor."; c.hx_allergies = "Bilinmiyor."; c.hx_social = "IV madde şüphesi.";
        c.exam_findings = {
            "Bilateral 1 mm TOPLU İĞNE PUPİL (Miyozis!), dudaklar siyanotik.",
            "Trakea orta hatta, travma izi yok.",
            "Bradikardik (56/dk), düzenli.",
            "Solunum 5/dk çok yüzeyel ama akciğerler temiz.",
            "Bağırsak sesleri belirgin AZALMIŞ, batın yumuşak.",
            "Normal.", "Sırtta travma yok.", "Antekübital bölgede iğne izleri.", "Siyanotik, soğuk.",
            "GKS 5 (E1 V1 M3), fokal lateralizasyon yok.",
            "Koma."
        };
        c.labs = {
            {"glukoz", "Parmak Ucu Glukoz", "Kapiller Glukoz: 88 mg/dL (Normal).", 0, false},
            {"abg",    "Arteriyel Kan Gazı", "pH 7.16, pCO2 74, HCO3 25, PaO2 50 (Akut Respiratuvar Asidoz!).", 2, true},
            {"ecg12",  "12-Derivasyon EKG", "Sinüs bradikardisi (56/dk), QTc normal.", 0, false}
        };
        c.critical_action_ids    = {"stab_bvm", "glukoz", "med_nalox"};
        c.critical_action_labels = {"Ambu / BVM ile Solut", "Glukoz ile Hipoglisemi Dışla", "IV/IM Nalokson 0.4 mg Uygula"};
        c.rules = {
            {"stab_bvm",  "✓ BVM ile etkili ventilasyon: SpO2 %95'e yükseldi!", 10, 8, 4, 17, 6, 0, 0, true, false, false},
            {"med_nalox", "✓ IV Nalokson 0.4 mg uygulandı! 60 sn içinde spontan solunum 16/dk döndü, GKS 14!", 22, 16, 10, 14, 11, 9, 0, true, false, true},
            {"med_benzo", "✕ KRİTİK HATA! Opioid komasına Benzodiazepin eklemek tam solunum arresti yaptı!", -12, -16, -10, -14, -4, -2, -1, false, true, false}
        };
        c.differential_pool = {"Akut Opioid Zehirlenmesi", "Organofosfat Zehirlenmesi", "Pons Kanaması", "Hipoglisemi Koması", "Alkol Zehirlenmesi"};
        c.teaching_points[0] = "Opioid triadı: Solunum depresyonu (<12/dk) + Miyozis (1-2 mm) + Koma -> Önce BVM + Nalokson!";
        c.teaching_points[1] = "Nalokson hedefi hastayı tamamen uyandırmak değil, etkili SOLUNUMUN (>12/dk) geri dönmesidir!";
        c.teaching_points[2] = "Nalokson yarı ömrü kısadır (30-60 dk) -> Uzun etkili opioidde tekrar apne riski için en az 2-4 saat izle!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 7: ORGANOPHOSPHATE POISONING ====================
    {
        CaseBlueprint c{};
        c.id = "case_007"; c.is_ai_generated = false;
        c.specialty = Specialty::Toxicology; c.difficulty = Difficulty::Attending;
        c.title = "Tarım İlacı & Aşırı Sekresyon";
        c.patient_name = "Hasan Çelik"; c.age = 46; c.sex = "E"; c.height_cm = 172; c.weight_kg = 76; c.code_status = "Full Code";
        c.ems_report = "112: Sera ilaçlarken fenalaşmış, kıyafetleri keskin sarımsak/kimyasal kokuyor!";
        c.triage_note = "46E, ağızdan bol köpüklü salya, sırılsıklam terli, istemsiz idrar/gaita, bradikardi 44/dk, SpO2 %84!";
        c.across_room = "Sırılsıklam terli, bol bronkore, kaslarda yaygın fasikülasyonlar, pupiller toplu iğne!";
        c.true_diagnosis = "Organofosfat (Kolinerjik) Zehirlenmesi";
        c.correct_disposition = 0; // YBÜ
        c.correct_consult = "Toksikoloji / Zehir Danışma";
        c.pathophysiology = "Asetilkolinesteraz inhibisyonu -> Aşırı ACh birikimi -> Muskarinik bronkore (ölüm nedeni!) + Nikotinik kas felci!";
        c.attending_hint = "Bronkore hastayı boğuyor! Yüksek doz tekrarlayan IV Atropin (hedef: akciğerin kuruması!) + Pralidoksim (PAM)!";
        c.initial_vitals = {44, 88, 54, 84, 28, 36.6f, 11, 134, RhythmKind::SinusBrady};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::CoarseCrackles;
        c.pupil_r_mm = 1; c.pupil_l_mm = 1;
        c.deteriorate_every_min = 4; c.det_d_sbp = -8; c.det_d_spo2 = -5; c.det_d_hr = -4;
        c.det_warning = "Bronkore artıyor, hasta kendi sekresyonlarında boğuluyor -> IV Atropin artır!";
        c.hx_hpi = "Eşi: 1 saat önce korumasız böcek ilacı sıktı, sonra kusma, terleme ve nefes darlığı başladı.";
        c.hx_pmh = "Yok."; c.hx_meds = "Yok."; c.hx_allergies = "Yok."; c.hx_social = "Çiftçi.";
        c.exam_findings = {
            "1 mm miyozis, yoğun gözyaşı (lakrimasyon) ve bol salya (siyalorö)!",
            "Keskin kimyasal koku, kıyafetler ıslak.",
            "Belirgin sinüs bradikardisi (44/dk).",
            "Her iki akciğerde yaygın kaba ral, bronkore ve bronkospazm!",
            "Hiperaktif bağırsak sesleri, kramplar, diyare.",
            "Üriner inkontinans.", "Sırt ıslak.",
            "Yaygın kas FASİKÜLASYONLARI ve proksimal güçsüzlük!",
            "Aşırı terli (diaforetik).", "GKS 11, konfüze.", "Ajite."
        };
        c.labs = {
            {"abg",   "Arteriyel Kan Gazı", "pH 7.26, pCO2 52, PaO2 58, Laktat 3.6.", 2, true},
            {"ecg12", "12-Derivasyon EKG", "Sinüs bradikardisi (44/dk), QTc hafif uzun.", 0, true},
            {"bmp",   "Biyokimya", "Na 139, K 3.8, Kr 1.0, Glukoz 134.", 3, false}
        };
        c.critical_action_ids    = {"med_atrop", "med_pam", "stab_o2_nrb", "stab_iv"};
        c.critical_action_labels = {"IV Atropin (Bronkore Kuruyana Dek!)", "IV Pralidoksim (PAM 1 g)", "%100 O2 + Aspirasyon", "IV Damar Yolu + Dekontamin."};
        c.rules = {
            {"med_atrop",   "✓ IV Atropin uygulandı! Akciğer bronkoresi kurudu, nabız 88/dk ve SpO2 %95'e çıktı!", 44, 24, 14, 11, -8, 2, 0, true, false, true},
            {"med_pam",     "✓ IV Pralidoksim (PAM) 30 dk yavaş infüzyonla nikotinik kas fasikülasyonlarını azalttı!", 4, 4, 2, 2, -2, 1, -1, true, false, false},
            {"stab_o2_nrb", "✓ %100 O2 ve hava yolu aspirasyonu sağlandı.", 0, 0, 0, 5, -2, 0, -1, true, false, false},
            {"rsi_eto_suc", "✕ HATA! Organofosfatta psödokolinesteraz inhibedir -> Süksinilkolin SAATLERCE uzamış felç yapar!", 0, -8, -4, -6, 0, -3, -1, false, true, false}
        };
        c.differential_pool = {"Organofosfat (Kolinerjik) Zehirlenmesi", "Akut Opioid Zehirlenmesi", "Akut Akciğer Ödemi", "Astım Atağı", "Mantar Zehirlenmesi"};
        c.teaching_points[0] = "Organofosfat öldüren bulgusu BRONKORE'dir! Atropin sonlandırma hedefi pupil değil, akciğerin kurumasıdır!";
        c.teaching_points[1] = "Kişisel koruyucu ekipman + kıyafet çıkarma + yıkama ikincil bulaşı önler; PAM nikotinik felci düzeltir!";
        c.teaching_points[2] = "Entübasyon gerekirse Süksinilkolin KULLANMA (uzamış paralizi!) -> Roküronyum seç!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 8: RUPTURED ECTOPIC PREGNANCY ====================
    {
        CaseBlueprint c{};
        c.id = "case_008"; c.is_ai_generated = false;
        c.specialty = Specialty::ObGynSurg; c.difficulty = Difficulty::Intern;
        c.title = "Genç Kadında Ani Karın Ağrısı & Senkop";
        c.patient_name = "Elif Karaca"; c.age = 26; c.sex = "K"; c.height_cm = 165; c.weight_kg = 56; c.code_status = "Full Code";
        c.ems_report = "112: Evde tuvalette bayılmış, şiddetli alt karın ağrısı ve solukluk.";
        c.triage_note = "26K, TA 78/46, HR 132, adet 3 hafta gecikmiş, lekelenme tarzı vajinal kanama!";
        c.across_room = "Çok soluk, terli, alt karnını tutuyor, hafif sağ omuz ağrısı tarifliyor!";
        c.true_diagnosis = "Rüptüre Ektopik Gebelik (Hemorajik Şok)";
        c.correct_disposition = 2; // Acil Ameliyathane!
        c.correct_consult = "Kadın Doğum (K.Doğum)";
        c.pathophysiology = "Tuba uterina rüptürü -> Masif hemoperitoneum (Kehr işareti: omuz ağrısı!) -> Evre III Hemorajik Şok -> Acil cerrahi!";
        c.attending_hint = "Doğurgan kadında karın ağrısı + şok = Hemen beta-hCG + eFAST + 2 IV + Kan ürünü + Acil K.Doğum!";
        c.initial_vitals = {132, 78, 46, 95, 24, 36.5f, 14, 96, RhythmKind::SinusTachy};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.abd_pain = {0, 0, 0, 1, 1, 1, 3, 3, 2};
        c.deteriorate_every_min = 4; c.det_d_sbp = -10; c.det_d_spo2 = -2; c.det_d_hr = 8;
        c.det_warning = "İç kanama sürüyor! TA 60'lara iniyor -> Kan transfüzyonu + Acil Ameliyathane!";
        c.hx_hpi = "2 saattir sağ alt kadranda ani yırtılır ağrı ve baş dönmesi, 3 haftadır adet gecikmesi var.";
        c.hx_pmh = "Geçirilmiş pelvik enfeksiyon (PID) öyküsü."; c.hx_meds = "Yok."; c.hx_allergies = "Yok."; c.hx_social = "Evli.";
        c.exam_findings = {
            "Konjonktivalar ileri derecede soluk.", "Boyun venleri düz.", "Taşikardik (132/dk).", "Akciğerler temiz.",
            "Alt kadranlarda (özellikle sağ alt ve suprapubik) şiddetli hassasiyet, defans ve REBOUND (+)!",
            "Hafif koyu vajinal lekelenme.", "CVA negatif.", "Soğuk ekstremiteler, kapiller dolum 3.5 sn.",
            "Soluk, soğuk terli.", "GKS 14, ortostatik baş dönmesi.", "Endişeli."
        };
        c.labs = {
            {"bhcg",  "İdrar / Serum beta-hCG", "beta-hCG: POZİTİF! (4.800 mIU/mL).", 1, true},
            {"efast", "Yatakbaşı eFAST / POCUS", "Morison ve Pelvik (Douglas) poşunda BOL SERBEST SIVI (Hemoperitoneum!) + Uterus BOŞ!", 0, true},
            {"cbc",   "Hemogram", "Hb 7.4 g/dL (HIZLI DÜŞÜŞ!), PLT 210.000.", 3, true}
        };
        c.critical_action_ids    = {"bhcg", "efast", "stab_iv", "bld_prbc", "consult_kdogum"};
        c.critical_action_labels = {"beta-hCG Testi", "Yatakbaşı eFAST (Serbest Sıvı!)", "2× Geniş IV Damar Yolu", "O Rh(-) Kan Transfüzyonu", "Acil K.Doğum / Ameliyathane"};
        c.rules = {
            {"bld_prbc", "✓ 2 Ü O Rh(-) ES transfüzyonu hemodinamiyi toparladı! Ameliyathaneye hazır!", -22, 26, 16, 2, -4, 1, 0, true, false, true},
            {"bld_mtp",  "✓ Masif transfüzyon (1:1:1) başlatıldı, tansiyon stabilize oldu!", -24, 28, 16, 2, -4, 1, 0, true, false, true},
            {"med_ns",   "✓ İlk 1 L SF verildi — devam eden kanamada kan ürünü ve cerrahi şart!", -8, 10, 6, 0, -1, 0, -1, false, false, false},
            {"abd_ct",   "✕ DİKKAT! Hemodinamik anstabil eFAST(+) hastayı BT'ye göndermek ciddi zaman kaybıdır!", 12, -16, -8, -1, 2, -1, -1, false, true, false}
        };
        c.differential_pool = {"Rüptüre Ektopik Gebelik (Hemorajik Şok)", "Akut Apandisit", "Over Kist Torsiyonu", "Pelvik İnflamatuvar Hastalık", "Üreter Taşı"};
        c.teaching_points[0] = "Doğurgan yaştaki HER karın ağrılı/senkoplu kadında ilk 2 dakikada beta-hCG bak!";
        c.teaching_points[1] = "Anstabil + eFAST(+) hemoperitoneum hastası BT'ye GÖTÜRÜLMEZ -> Kan ürünü + Doğrudan Ameliyathane!";
        c.teaching_points[2] = "Rh(-) gebelerde ektopik sonrası 72 saat içinde Anti-D (RhoGAM) unutulmamalıdır!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 9: SEPTIC SHOCK (Urosepsis) ====================
    {
        CaseBlueprint c{};
        c.id = "case_009"; c.is_ai_generated = false;
        c.specialty = Specialty::Internal; c.difficulty = Difficulty::Intern;
        c.title = "Yüksek Ateş, Konfüzyon & Hipotansiyon";
        c.patient_name = "Fatma Özkan"; c.age = 74; c.sex = "K"; c.height_cm = 158; c.weight_kg = 65; c.code_status = "Full Code";
        c.ems_report = "112: 3 gündür idrar yanması ve üşüme-titreme, bugün tamamen sersemlemiş.";
        c.triage_note = "74K, Ateş 39.4°C, TA 76/42 (MAP 53!), HR 128, SS 26, GKS 13 (qSOFA 3/3!).";
        c.across_room = "Sıcak kızarık cilt, titriyor, konfüze, hızlı soluyor!";
        c.true_diagnosis = "Ürosepsis & Septik Şok";
        c.correct_disposition = 0; // YBÜ
        c.correct_consult = "Yoğun Bakım (YBÜ)";
        c.pathophysiology = "Gram(-) piyelonefrit kaynaklı sistemik sitokin fırtınası -> Vazoplejik şok (SVR↓↓) + yüksek laktat! 1. Saat Paketi hayat kurtarır!";
        c.attending_hint = "Sepsis 1. Saat Paketi: Laktat + 2 Set Kültür + Geniş IV Antibiyotik + 30 mL/kg SF + MAP <65 sürerse Noradrenalin!";
        c.initial_vitals = {128, 76, 42, 92, 26, 39.4f, 13, 168, RhythmKind::AtrialFib};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.abd_pain = {0, 0, 0, 2, 0, 0, 0, 2, 0};
        c.deteriorate_every_min = 4; c.det_d_sbp = -8; c.det_d_spo2 = -2; c.det_d_hr = 6;
        c.det_warning = "MAP 50'nin altına düşüyor -> 1. saat antibiyotik + sıvı + Noradrenalin!";
        c.hx_hpi = "Kızı anlatıyor: 3 gündür idrarı yanıyor ve kokulu, sabahtan beri bizi tanıyamıyor.";
        c.hx_pmh = "Tip 2 DM, tekrarlayan İYE."; c.hx_meds = "Metformin 1000 mg."; c.hx_allergies = "Yok."; c.hx_social = "Evde yaşıyor.";
        c.exam_findings = {
            "Kuru dil, pupiller 3 mm normal.", "Boyun yumuşak, ense sertliği yok.",
            "Hızlı düzensiz ritim (AF 128/dk), sıcak perifer.", "Akciğer bazalleri temiz.",
            "Suprapubik hassasiyet, defans yok.", "İdrar bulanık ve kötü kokulu.",
            "SAĞ CVA (Kostovertebral Açı) perküsyonu ŞİDDETLİ POZİTİF!",
            "Ekstremiteler SICAK-kızarık (vazopleji!), ödem yok.", "Sıcak, ateşli.",
            "GKS 13 (konfüze/deliryum), fokal defisit yok.", "Dezoryante."
        };
        c.labs = {
            {"abg",  "AKG + Laktat", "pH 7.30, HCO3 16, Laktat 5.4 mmol/L (AĞIR DOKU HİPOPERFÜZYONU!).", 2, true},
            {"cbc",  "Hemogram", "WBC 21.400 (%90 PMN + sola kayma!), Hb 11.8, PLT 118.000.", 3, true},
            {"tit",  "Tam İdrar Tetkiki", "Lökosit Esteraz +++, Nitrit POZİTİF, bol bakteri & lökosit silendiri!", 2, true},
            {"bmp",  "Biyokimya", "Kr 2.2 (ABY!), BUN 44, Na 135, K 4.6.", 3, true},
            {"cult", "2 Set Kan Kültürü", "2 set kan + idrar kültürü antibiyotik öncesi alındı!", 1, true}
        };
        c.critical_action_ids    = {"cult", "med_abx", "med_ns", "med_norepi"};
        c.critical_action_labels = {"2 Set Kan Kültürü Al", "İlk 1 Saatte Geniş IV Antibiyotik", "IV Kristalloid (30 mL/kg)", "IV Noradrenalin (Hedef MAP ≥65)"};
        c.rules = {
            {"med_abx",    "✓ Geniş spektrumlu IV Antibiyotik 1. saat içinde başlandı!", -4, 2, 2, 0, 0, 0, -1, true, false, false},
            {"med_ns",     "✓ Kristalloid bolus (2 L) verildi — MAP 58'e çıktı, vazopressör desteği gerekiyor!", -12, 12, 8, 2, -3, 0, -1, true, false, false},
            {"med_norepi", "✓ IV Noradrenalin infüzyonu başlandı -> TA 108/64 (MAP 79 mmHg) stabilize oldu!", -16, 28, 18, 3, -4, 1, -1, true, false, true},
            {"med_lasix",  "✕ HATA! Hipovolemik vazoplejik septik şokta Furosemid böbreği ve tansiyonu çökertti!", 14, -20, -10, -1, 2, -1, -1, false, true, false}
        };
        c.differential_pool = {"Ürosepsis & Septik Şok", "Kardiyojenik Şok", "Bakteriyel Menenjit", "Akut Kolesistit", "Adrenal Kriz"};
        c.teaching_points[0] = "Septik şokta 1. Saat Paketi: Laktat + 2 Kültür + Geniş IV Antibiyotik + 30 mL/kg Kristalloid!";
        c.teaching_points[1] = "Sıvıya rağmen MAP <65 mmHg sürüyorsa 1. seçenek vazopressör IV NORADRENALİNDİR!";
        c.teaching_points[2] = "Yaşlıda idrar yolu enfeksiyonu ateşsiz bile sadece akut deliryum ve şokla gelebilir!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 10: MASSIVE PULMONARY EMBOLISM ====================
    {
        CaseBlueprint c{};
        c.id = "case_010"; c.is_ai_generated = false;
        c.specialty = Specialty::Cardiology; c.difficulty = Difficulty::Attending;
        c.title = "Diz Ameliyatı Sonrası Ani Dispne & Senkop";
        c.patient_name = "Selim Aydın"; c.age = 59; c.sex = "E"; c.height_cm = 178; c.weight_kg = 88; c.code_status = "Full Code";
        c.ems_report = "112: 10 gün önce diz protezi olmuş, bugün ayağa kalkınca ani nefes darlığı ve bayılma.";
        c.triage_note = "59E, SpO2 %84, TA 80/50, HR 134, SS 30! Akciğer grafisi temiz ama ağır hipoksi ve şok!";
        c.across_room = "Ağır takipneik, terli, JVD belirgin, sağ bacak şiş!";
        c.true_diagnosis = "Masif Pulmoner Emboli (Obstrüktif Şok)";
        c.correct_disposition = 0; // YBÜ
        c.correct_consult = "Yoğun Bakım (YBÜ)";
        c.pathophysiology = "Büyük eyer trombüs pulmoner arteri tıkayıp akut RV yetmezliği ve obstrüktif şok yapar -> Sistemik Tromboliz (tPA) + Heparin!";
        c.attending_hint = "Temiz akciğer + ağır hipoksi + DVT + şok + S1Q3T3 = Masif PE! Heparin + Yatakbaşı EKO/BTPA + IV Tromboliz (tPA)!";
        c.initial_vitals = {134, 80, 50, 84, 30, 37.1f, 14, 112, RhythmKind::PeS1Q3T3};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.deteriorate_every_min = 4; c.det_d_sbp = -9; c.det_d_spo2 = -4; c.det_d_hr = 8;
        c.det_warning = "RV yetmezliği derinleşiyor -> Sistemik Tromboliz (tPA) veya kateter trombektomi düşün!";
        c.hx_hpi = "10 gün önce sağ diz protezi oldum, kan sulandırıcıyı 3 gün önce bıraktım, bugün nefesim kesildi.";
        c.hx_pmh = "10 gün önce diz protezi (kanama kontrendikasyonu yok, >10g temiz yara).";
        c.hx_meds = "Ağrı kesici."; c.hx_allergies = "Yok."; c.hx_social = "Sigara yok.";
        c.exam_findings = {
            "Hafif siyanotik dudaklar.", "Belirgin JVD (+), trakea orta hatta.",
            "Taşikardik (134/dk), sert P2 duyuluyor.", "Her iki akciğer TAMAMEN TEMİZ (ral/wheezing yok!).",
            "Batın yumuşak.", "Normal.", "Normal.",
            "SAĞ BALDIR SOLA GÖRE +4 cm ŞİŞ, sıcak ve hassas (DVT+)!", "Terli.",
            "GKS 14, endişeli.", "Anksiyöz."
        };
        c.labs = {
            {"ecg12", "12-Derivasyon EKG", "Sinüs taşikardisi (134/dk) + S1Q3T3 paterni + V1-V3 T negatifliği (RV yüklenmesi!).", 0, true},
            {"efast", "Yatakbaşı EKO / POCUS", "Sağ Ventrikül ileri derecede DİLATE (RV > LV, D-şekilli septum!) + Sağ femoral ven komprese OLMUYOR (DVT+)!", 0, true},
            {"btpa",  "Toraks BTPA", "Ana pulmoner arter çatallanmasında dev EYER TROMBÜS (Masif PE!) + RV/LV >1.4!", 5, true},
            {"abg",   "Arteriyel Kan Gazı", "pH 7.47, PaO2 54, pCO2 27, Laktat 3.9 (Hipoksemi + Resp. Alkaloz!).", 2, true}
        };
        c.critical_action_ids    = {"stab_o2_nrb", "efast", "med_hep", "med_tpa"};
        c.critical_action_labels = {"%100 O2 Desteği", "Yatakbaşı EKO (RV Yüklenmesi)", "IV Heparin (UFH)", "Sistemik Tromboliz (IV tPA)"};
        c.rules = {
            {"stab_o2_nrb", "✓ %100 O2 ile hipoksemi kısmen düzeldi (%91).", -6, 2, 0, 7, -3, 0, -1, true, false, false},
            {"med_hep",     "✓ IV UFH Heparin başlandı — yeni pıhtı büyümesi durduruldu!", -4, 4, 2, 1, -1, 0, -1, true, false, false},
            {"med_tpa",     "✓ Masif PE için IV Alteplaz (tPA) uygulandı! Pıhtı çözülüyor, TA 114/72 ve SpO2 %96!", -34, 34, 22, 10, -10, 1, 0, true, false, true},
            {"med_ns",      "DİKKAT: Masif PE'de aşırı sıvı yüklemesi dilate RV'yi daha fazla gerip şoku bozabilir!", 6, -8, -4, -1, 1, 0, -1, false, true, false}
        };
        c.differential_pool = {"Masif Pulmoner Emboli (Obstrüktif Şok)", "Anterior STEMI", "Tansiyon Pnömotoraks", "Akut Akciğer Ödemi", "Aort Diseksiyonu"};
        c.teaching_points[0] = "Temiz akciğer + ağır hipoksi + taşikardi + DVT + şok = Masif Pulmoner Emboli!";
        c.teaching_points[1] = "Masif PE (SBP <90) hayat kurtarıcı tedavisi Sistemik Tromboliz (IV tPA) + Heparindir!";
        c.teaching_points[2] = "Dilate sağ ventriküle aşırı sıvı yüklemekten kaçın — gerekirse Noradrenalinle MAP ≥65 tut!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 11: PEDIATRIC SEVERE CROUP / AIRWAY ====================
    {
        CaseBlueprint c{};
        c.id = "case_011"; c.is_ai_generated = false;
        c.specialty = Specialty::Pediatrics; c.difficulty = Difficulty::Student;
        c.title = "Çocukta Havlar Öksürük & Stridor";
        c.patient_name = "Ege Yılmaz"; c.age = 3; c.sex = "E"; c.height_cm = 96; c.weight_kg = 15; c.code_status = "Full Code";
        c.ems_report = "Anne-babasıyla gece 02:00'de acile getirildi.";
        c.triage_note = "3 yaş (15 kg) erkek, 2 gündür nezle, gece ani fok/havlar tarzda öksürük ve istirahatte stridor! SpO2 %90, Ateş 38.1°C.";
        c.across_room = "Annenin kucağında, suprasternal çekilme ve istirahatte inspiratuar stridor var, salya akması YOK.";
        c.true_diagnosis = "Ağır Akut Laringotrakeit (Krup)";
        c.correct_disposition = 4; // Acil Gözlem (Adrenalin sonrası 3-4 saat!)
        c.correct_consult = "Pediatri / KBB";
        c.pathophysiology = "Parainfluenza virüsü subglottik ödem yapar; çocuğu ağlatmadan Sistemik Steroid + Nebül Adrenalin hava yolunu hızla açar!";
        c.attending_hint = "Çocuğu annenin kucağında sakin tut! Sistemik Steroid (Deksa/Prednol) + O2 + Nebül/İnhale destek (Salya/tripod yoksa epiglottit değil!).";
        c.initial_vitals = {142, 94, 58, 90, 38, 38.1f, 15, 92, RhythmKind::SinusTachy};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::InspStridor;
        c.deteriorate_every_min = 5; c.det_d_sbp = -2; c.det_d_spo2 = -3; c.det_d_hr = 8;
        c.det_warning = "Çocuk yoruluyor, çekilmeler ve stridor artıyor!";
        c.hx_hpi = "Anne: 2 gündür burnu akıyordu, gece yarısı fok gibi öksürüp nefes alırken ötme sesiyle uyandı. Aşıları tam.";
        c.hx_pmh = "Sağlıklı, tüm aşıları (Hib dahil) tam."; c.hx_meds = "Yok."; c.hx_allergies = "Yok."; c.hx_social = "Kreşe gidiyor.";
        c.exam_findings = {
            "Ses kısık, burun akıntısı var; SALYA AKMASI YOK, yutabiliyor (boğaza zorla abeslang sokulmadı!).",
            "Suprasternal çekilme belirgin.", "Taşikardik (142/dk), normal sesler.",
            "İstirahatte belirgin İNSPİRATUAR STRİDOR, akciğer bazalleri temiz.",
            "Batın yumuşak.", "Normal.", "Normal.", "Kapiller dolum <2 sn.", "Ilık, döküntü yok.",
            "GKS 15, anneye tutunuyor.", "Huzursuz ama sakinleşebiliyor."
        };
        c.labs = {
            {"cxr", "Boyun / Akciğer Grafisi", "Subglottik daralma ('Kalem Ucu / Steeple İşareti')! Akciğerler temiz.", 3, true}
        };
        c.critical_action_ids    = {"stab_o2_nasal", "med_steroid", "med_salb"};
        c.critical_action_labels = {"Nemli Oksijen (Annenin Kucağında)", "Sistemik Steroid (Deksa/Prednol)", "Nebül Solunum Desteği"};
        c.rules = {
            {"med_steroid",   "✓ Sistemik Steroid (0.6 mg/kg Deksa/Prednol) subglottik ödemi hızla geriletiyor!", -22, 4, 2, 7, -12, 0, 0, true, false, true},
            {"stab_o2_nasal", "✓ Annenin kucağında sakinleştirilerek nemli O2 verildi (SpO2 %96!).", -8, 0, 0, 6, -4, 0, -1, true, false, false},
            {"med_salb",      "✓ Nebülizasyon nemli buhar/bronkodilatasyon ile solunum işini rahatlattı.", -4, 0, 0, 2, -2, 0, -1, true, false, false},
            {"med_benzo",     "✕ HATA! Üst hava yolu darlığı olan çocukta sedatif solunumu baskılar!", -10, -8, -4, -10, -12, -4, -1, false, true, false}
        };
        c.differential_pool = {"Ağır Akut Laringotrakeit (Krup)", "Akut Epiglottit", "Yabancı Cisim Aspirasyonu", "Akut Bronşiolit", "Anafilaksi"};
        c.teaching_points[0] = "Krup (Parainfluenza): Havlar öksürük + ses kısıklığı + inspiratuar stridor -> Tek doz Steroid (0.6 mg/kg Deksa)!";
        c.teaching_points[1] = "İstirahatte stridorda Nebül Adrenalin eklenir ve rebound ödem için 3-4 saat acilde gözlenir!";
        c.teaching_points[2] = "Çocuğu ağlatma (ağlama subglottik türbülansı katlar!) ve salya/tripod varsa Epiglottit düşün!";
        list.push_back(std::move(c));
    }

    // ==================== CASE 12: EPIDURAL HEMATOMA (Lucid Interval + Uncal Herniation!) ====================
    {
        CaseBlueprint c{};
        c.id = "case_012"; c.is_ai_generated = false;
        c.specialty = Specialty::Trauma; c.difficulty = Difficulty::Attending;
        c.title = "Bisiklet Düşmesi & Ani Bilinç Kapanması";
        c.patient_name = "Murat Koç"; c.age = 34; c.sex = "E"; c.height_cm = 180; c.weight_kg = 79; c.code_status = "Full Code";
        c.ems_report = "112: 2 saat önce kasksız bisikletten sağ şakağına düşmüş, kısa bayılıp tamamen açılmış; 15 dk önce aniden kusup komaya girmiş!";
        c.triage_note = "34E, GKS 7, TA 194/106, HR 48 (Cushing Triadı!), SAĞ PUPİL 7 mm DİLATE FİKS!";
        c.across_room = "Komatöz (GKS 7), bradikardik, sağ şakakta şişlik, sağ göz bebeği dev ve ışıksız!";
        c.true_diagnosis = "Sağ Akut Epidural Hematom + Unkal Herniyasyon";
        c.correct_disposition = 2; // Acil Ameliyathane (Kraniyotomi!)
        c.correct_consult = "Beyin Cerrahisi";
        c.pathophysiology = "Temporal kırıkta A. meningea media yırtığı -> Lucid interval -> Hızla büyüyen bikonveks (lens) hematom -> Sağ CN III basısı ve herniyasyon!";
        c.attending_hint = "GKS ≤8 -> RSI Entübasyon + Başı 30° yükselt + Hiperozmolar (%3 NaCl/Mannitol) + Acil Beyin BT + Beyin Cerrahisi (STEROİD YASAK!)!";
        c.initial_vitals = {48, 194, 106, 91, 10, 36.7f, 7, 118, RhythmKind::SinusBrady};
        c.heart_sound = HeartSoundKind::Normal; c.lung_sound = LungSoundKind::NormalVesicular;
        c.pupil_r_mm = 7; c.pupil_l_mm = 3; c.pupil_r_rx = false; c.pupil_l_rx = true;
        c.deteriorate_every_min = 4; c.det_d_sbp = 8; c.det_d_spo2 = -4; c.det_d_hr = -6;
        c.det_warning = "HERNİYASYON İLERLİYOR! Cushing triadı ağırlaşıyor -> %3 NaCl/Mannitol + Entübasyon + Beyin Cer.!";
        c.hx_hpi = "Arkadaşı: Düştükten sonra 1 saat normal konuştu ('Lucid interval'), sonra şiddetli baş ağrısı, fışkırır kusma ve koma!";
        c.hx_pmh = "Sağlıklı."; c.hx_meds = "Yok."; c.hx_allergies = "Yok."; c.hx_social = "Sporcu.";
        c.exam_findings = {
            "Sağ temporalde skalp hematomu; SAĞ PUPİL 7 mm DİLATE FİKS (CN III basısı!), sol 3 mm reaktif!",
            "Servikal boyunluk takılı, trakea orta hatta.",
            "Cushing bradikardisi (48/dk), hipertansif (194/106).",
            "Düzensiz yavaş solunum (10/dk), akciğerler temiz.",
            "Batın yumuşak.", "Normal.", "Log-roll temiz.",
            "Sol kolda ağrıya zayıf yanıt (kontralateral hemiparezi!).", "Normal.",
            "GKS 7 (E1 V2 M4), anizokori (sağ 7mm fiks), sol hemiparezi + sol Babinski (+)!",
            "Komatöz."
        };
        c.labs = {
            {"head_ct", "Kontrastsız Beyin BT", "SAĞ TEMPORALDE BİKONVEKS (LENS) 3.5 cm EPİDURAL HEMATOM (sütür geçmiyor!) + 11 mm sola orta hat şifti!", 4, true},
            {"glukoz",  "Parmak Ucu Glukoz", "Kapiller Glukoz: 118 mg/dL.", 0, false},
            {"c_ct",    "Servikal BT", "Servikal kırık yok.", 5, false}
        };
        c.critical_action_ids    = {"rsi_ket_roc", "stab_pos30", "med_hs3", "head_ct", "consult_beyincer"};
        c.critical_action_labels = {"RSI Hava Yolu (GKS ≤8)", "Başı 30° Yükselt", "IV %3 NaCl / Mannitol (ICP↓)", "Acil Kontrastsız Beyin BT", "Acil Beyin Cerrahisi (Kraniyotomi)"};
        c.rules = {
            {"rsi_ket_roc", "✓ Kontrollü RSI Entübasyon yapıldı, SpO2 %99 ve normokapni korundu!", 16, -12, -6, 8, 6, 0, 0, true, false, false},
            {"med_hs3",     "✓ IV %3 Hipertonik NaCl / Mannitol uygulandı -> KİBAS düştü, Cushing bradikardisi toparladı!", 18, -28, -14, 2, 2, 1, 0, true, false, true},
            {"stab_pos30",  "✓ Baş 30° yükseltilip boyun nötr hizalandı (venöz drenaj arttı).", 0, -4, -2, 1, 0, 0, -1, true, false, false},
            {"med_steroid", "✕ KRİTİK HATA (CRASH Çalışması)! Kafa travmasında Steroid mortaliteyi ARTIRIR — KONTRENDİKE!", 4, 8, 4, 0, 0, -1, -1, false, true, false}
        };
        c.differential_pool = {"Sağ Akut Epidural Hematom + Unkal Herniyasyon", "Akut Subdural Hematom", "Subaraknoid Kanama", "İskemik İnme", "Opioid Koması"};
        c.teaching_points[0] = "Epidural Hematom: Temporal kırık (A. meningea media) + Lucid Interval + Bikonveks (Lens) BT -> Acil Kraniyotomi!";
        c.teaching_points[1] = "Unkal Herniyasyon: İpsilateral dilate fiks pupil + kontralateral hemiparezi + Cushing triadı -> %3 NaCl/Mannitol!";
        c.teaching_points[2] = "Kafa travmasında hipoksi ve hipotansiyondan kaçın, STEROİD KESİNLİKLE VERME!";
        list.push_back(std::move(c));
    }

    return list;
}

} // namespace builtin
} // namespace medsim3ds
