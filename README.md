# MedSim3DS v1.0 Final — Nintendo 3DS Gemini Pro AI Klinik Vaka Simülatörü

Nintendo 3DS (Old 3DS · 2DS · New 3DS) için geliştirilmiş, **Full Code Medical Simulation** 8-panel resüsitasyon odası akışını, **açık dünya serbest AI komutlarını** ve **SD karta kalıcı kaydedilen sonsuz AI vaka fabrikasını** bir araya getiren bağımsız 3DS uygulaması (`UniqueId: 0x4D510`, `EKG3DS` ve `Acil3DS` ile yan yana sorunsuz kurulur).

---

## Temel Özellikler

* **Doğrudan 3DS → Gemini API (`socInit` + `libcurl` + `mbedTLS`):** Araya sunucu gerekmez; Google Trust Services kök sertifikaları (`romfs/certs/gts_roots.pem`) gömülüdür. Tüm API istekleri arka plan iş parçacığında (`threadCreate`) çalışır, canlı EKG ve vital monitör 60 FPS akmaya devam eder.
* **Güvenli API Anahtarı & Model Seçimi:** Anahtar koda gömülmez — SD kartta `sdmc:/3ds/MedSim3DS/api_key.txt` içine yazabilir veya **`START → Ayarlar → Gemini API Anahtarı`** ile 3DS klavyesinden girip **`Bağlantıyı Test Et`** ile doğrulayabilirsin. 3 profil: *Hibrit (`2.5-Pro` Vaka/Karne + `2.5-Flash` Canlı Tur)* · *Tam Pro* · *Tam Flash*.
* **8 Full Code Paneli + Açık Dünya (`X`):**
  1. **`Hasta`** *(Demografi, OPQRST/AMPLE, Attending İpucu, Hemşire + `X: Hastaya Serbest Soru`)*
  2. **`Muayene`** *(11 Tam Sistem + Canlı `ndsp` Kalp/Akciğer Oskültasyonu + `X: Özel Muayene`)*
  3. **`Stabilize`** *(12 ABCs: Monitör, IV/IO, O2/BVM/CPAP, Glukoz, Pedler, Boyunluk)*
  4. **`Ayırıcı`** *(Ayırıcı Tanı Havuzu + `X: Serbest Tanı Ekle`)*
  5. **`Tetkik`** *(24 Yatakbaşı/Lab/Görüntüleme + Gerçekçi Gecikme + `X: Nadir Test İste`)*
  6. **`Müdahale`** *(12 Full Code Kategorisi · 54 Girişim/Kan/İlaç/Antidot + `X: Serbest Doz/Emir`)*
  7. **`İletişim`** *(12 Branş Konsültasyonu + `X: Konsültan/Aile İletişimi`)*
  8. **`Devir`** *(6 Dispozisyon + Kesin Tanı → 5 Eksenli OSCE Karnesi & Kişiselleştirilmiş AI Geri Bildirimi)*
* **5 Canlı Üst Ekran Görünümü (`Y`):** *Monitör + Akış · 12-Derivasyon EKG · Sonuçlar · 9-Kadran/Pupil Muayene Görseli · Zaman Damgalı Chart*.
* **12 Yerleşik Vaka (Çevrimdışı Hazır) + Sonsuz Kalıcı AI Vaka Fabrikası:** Ana ekrandan **`+ AI Vaka (X)`** ile istediğin branş, zorluk ve serbest konuda yeni vaka üret; uygulama JSON'u doğrulayıp **`sdmc:/3ds/MedSim3DS/cases/ai_XXXX.json`** olarak kalıcı kaydeder — artık çevrimdışı da tekrar oynayabilirsin.

---

## Codespaces Tek Komutla GitHub Derleme (`.3dsx` & `.cia`)

```bash
unzip -oq MedSim3DS-v1.0-Final.zip -d _tmp_medsim && \
cp -a _tmp_medsim/MedSim3DS/. . && \
rm -rf _tmp_medsim MedSim3DS-v1.0-Final.zip scripts/__pycache__ && \
make test && make test-clean && \
git add -A && \
git commit -m "MedSim3DS v1.0 Final" && \
git push
```

GitHub **Actions** otomatik olarak `3ds-curl`, `3ds-mbedtls` ve `3ds-zlib` kurup derler; **Artifacts → `MedSim3DS-v1.0-Final`** içinden `MedSim3DS.cia` (FBI ile kur) veya `MedSim3DS.3dsx` dosyasını indir.
