#include "audio.hpp"

#ifdef __3DS__
#include <3ds.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace medsim3ds {
namespace audio {

namespace {

constexpr int   kRate      = 22050;
constexpr int   kTickLen   = 220;
constexpr int   kConfLen   = 1100;
constexpr int   kErrLen    = 2400;
constexpr int   kAlarmLen  = 3200;
constexpr int   kHeartLen  = 22050; // 1.00 s S1-murmur-S2 cycle
constexpr int   kLungLen   = 35280; // 1.60 s full breath cycle
constexpr float kTwoPi     = 6.28318530f;

enum Slot : int {
    kTick = 0, kConf, kErr, kAlarm,
    kH0, kH1, kH2, kH3, kH4, kH5,
    kL0, kL1, kL2, kL3, kL4, kL5,
    kSlotCnt
};

bool        g_ready  = false;
bool        g_failed = false;
int16_t*    g_pcm[kSlotCnt]{};
ndspWaveBuf g_wbuf[kSlotCnt]{};

int16_t clamp_pcm(float s) {
    int v = static_cast<int>(s * 32767.0f);
    return static_cast<int16_t>(std::clamp(v, -32767, 32767));
}

float hash_n(uint32_t n) {
    n = (n << 13) ^ n;
    uint32_t m = (n * (n * n * 15731u + 789221u) + 1376312589u) & 0x7fffffffu;
    return 1.0f - static_cast<float>(m) / 1073741824.0f;
}

void build_heart(int16_t* dst, int len, int kind) {
    float lp = 0.0f;
    for (int i = 0; i < len; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate);
        float wn = hash_n(static_cast<uint32_t>(i * 19 + kind * 733));
        lp = lp * 0.85f + wn * 0.15f;
        float gain = (kind == 5) ? 0.28f : 0.85f; // Muffled tamponade!
        // S1 at 0.08s (58 Hz), S2 at 0.42s (82 Hz)
        float s1 = std::exp(-std::pow((sec - 0.08f) / 0.022f, 2.0f)) * std::sin(kTwoPi * 58.0f * sec) * 0.65f;
        float s2 = std::exp(-std::pow((sec - 0.42f) / 0.018f, 2.0f)) * std::sin(kTwoPi * 82.0f * sec) * 0.55f;
        float extra = 0.0f;
        if (kind == 1) { // S3 Gallop at 0.56s
            extra = std::exp(-std::pow((sec - 0.56f) / 0.020f, 2.0f)) * std::sin(kTwoPi * 44.0f * sec) * 0.45f;
        } else if (kind == 2 && sec > 0.10f && sec < 0.40f) { // AS systolic diamond
            float u = (sec - 0.10f) / 0.30f;
            extra = lp * std::sin(3.14159f * u) * 0.55f;
        } else if (kind == 3 && sec > 0.08f && sec < 0.42f) { // MR holosystolic
            extra = lp * 0.45f;
        } else if (kind == 4) { // Pericardial scratchy rub (3 components)
            float e1 = std::exp(-std::pow((sec - 0.24f) / 0.03f, 2.0f));
            float e2 = std::exp(-std::pow((sec - 0.52f) / 0.03f, 2.0f));
            extra = wn * (e1 + e2) * 0.35f;
        }
        dst[i] = clamp_pcm((s1 + s2 + extra) * gain);
    }
}

void build_lung(int16_t* dst, int len, int kind) {
    float lp1 = 0.0f, lp2 = 0.0f;
    for (int i = 0; i < len; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate);
        float wn = hash_n(static_cast<uint32_t>(i * 23 + kind * 1301));
        lp1 = lp1 * 0.84f + wn * 0.16f;
        lp2 = lp2 * 0.94f + lp1 * 0.06f;
        float band = lp1 - lp2 * 0.40f;
        float insp = (sec >= 0.04f && sec < 0.68f) ? std::sin(3.14159f * (sec - 0.04f) / 0.64f) : 0.0f;
        float expi = (sec >= 0.72f && sec < 1.48f) ? std::sin(3.14159f * (sec - 0.72f) / 0.76f) * (kind == 3 ? 0.90f : 0.42f) : 0.0f;
        float s = band * (insp + expi) * (kind == 5 ? 0.07f : 0.45f);
        if (kind == 1 && sec >= 0.34f && sec < 0.66f) {
            static constexpr float kP[8] = {0.36f,0.40f,0.44f,0.48f,0.52f,0.56f,0.60f,0.64f};
            for (float tp : kP) { float dt = sec - tp; if (dt >= 0.0f && dt < 0.008f) s += std::sin(kTwoPi * 1350.0f * dt) * std::exp(-450.0f * dt) * 0.42f; }
        }
        if (kind == 2 && (insp > 0.15f || expi > 0.15f)) s += std::sin(kTwoPi * 150.0f * sec) * (insp * 0.25f + expi * 0.30f);
        if (kind == 3 && expi > 0.05f) s += (std::sin(kTwoPi * 485.0f * sec) * 0.26f + std::sin(kTwoPi * 660.0f * sec) * 0.18f) * expi;
        if (kind == 4 && insp > 0.05f) s += (std::sin(kTwoPi * 820.0f * sec) * 0.30f + std::sin(kTwoPi * 1640.0f * sec) * 0.10f) * insp;
        dst[i] = clamp_pcm(s * 0.85f);
    }
}

bool ensure_init() {
    if (g_ready)  return true;
    if (g_failed) return false;
    if (R_FAILED(ndspInit())) { g_failed = true; return false; }

    const int lens[kSlotCnt] = {
        kTickLen, kConfLen, kErrLen, kAlarmLen,
        kHeartLen, kHeartLen, kHeartLen, kHeartLen, kHeartLen, kHeartLen,
        kLungLen, kLungLen, kLungLen, kLungLen, kLungLen, kLungLen
    };
    for (int s = 0; s < kSlotCnt; ++s) {
        g_pcm[s] = static_cast<int16_t*>(linearAlloc(static_cast<size_t>(lens[s]) * sizeof(int16_t)));
        if (!g_pcm[s]) {
            for (int k = 0; k < s; ++k) { linearFree(g_pcm[k]); g_pcm[k] = nullptr; }
            ndspExit(); g_failed = true; return false;
        }
    }
    for (int i = 0; i < kTickLen; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kTickLen);
        g_pcm[kTick][i] = clamp_pcm(std::sin(kTwoPi * (500.0f - 160.0f * t) * (static_cast<float>(i) / static_cast<float>(kRate))) * std::exp(-7.5f * t) * 0.16f);
    }
    for (int i = 0; i < kConfLen; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate), t = static_cast<float>(i) / static_cast<float>(kConfLen);
        float f = (t < 0.45f) ? 660.0f : 990.0f;
        g_pcm[kConf][i] = clamp_pcm(std::sin(kTwoPi * f * sec) * std::exp(-6.5f * (t < 0.45f ? t : (t - 0.45f))) * 0.22f);
    }
    for (int i = 0; i < kErrLen; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate), t = static_cast<float>(i) / static_cast<float>(kErrLen);
        g_pcm[kErr][i] = clamp_pcm(std::sin(kTwoPi * 230.0f * sec) * std::exp(-4.5f * t) * std::sin(3.14159f * t) * 0.22f);
    }
    for (int i = 0; i < kAlarmLen; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate), t = static_cast<float>(i) / static_cast<float>(kAlarmLen);
        float f = (t < 0.5f) ? 980.0f : 780.0f;
        g_pcm[kAlarm][i] = clamp_pcm(std::sin(kTwoPi * f * sec) * std::sin(3.14159f * t) * 0.22f);
    }
    for (int h = 0; h < 6; ++h) build_heart(g_pcm[kH0 + h], kHeartLen, h);
    for (int l = 0; l < 6; ++l) build_lung(g_pcm[kL0 + l], kLungLen, l);

    for (int s = 0; s < kSlotCnt; ++s) {
        DSP_FlushDataCache(g_pcm[s], static_cast<u32>(lens[s] * sizeof(int16_t)));
        std::memset(&g_wbuf[s], 0, sizeof(g_wbuf[s]));
        g_wbuf[s].data_vaddr = g_pcm[s];
        g_wbuf[s].nsamples   = static_cast<u32>(lens[s]);
    }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    for (int ch = 0; ch < 3; ++ch) {
        ndspChnReset(ch); ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, static_cast<float>(kRate)); ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        float mix[12] = {0.5f, 0.5f, 0,0,0,0,0,0,0,0,0,0};
        ndspChnSetMix(ch, mix);
    }
    g_ready = true;
    return true;
}

void trigger(int ch, int slot, bool enabled, float gain = 0.50f) {
    if (!enabled || !ensure_init() || !g_pcm[slot]) return;
    float mix[12] = {gain, gain, 0,0,0,0,0,0,0,0,0,0};
    ndspChnSetMix(ch, mix);
    ndspChnWaveBufClear(ch);
    g_wbuf[slot].status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(ch, &g_wbuf[slot]);
}

} // namespace

void init() {}
void exit() {
    if (!g_ready) return;
    for (int ch = 0; ch < 3; ++ch) ndspChnWaveBufClear(ch);
    for (int s = 0; s < kSlotCnt; ++s) { if (g_pcm[s]) { linearFree(g_pcm[s]); g_pcm[s] = nullptr; } }
    ndspExit();
    g_ready = false;
}

void play_tick(bool en)    { trigger(0, kTick,  en, 0.42f); }
void play_confirm(bool en) { trigger(0, kConf,  en, 0.46f); }
void play_error(bool en)   { trigger(0, kErr,   en, 0.46f); }
void play_alarm(bool en)   { trigger(1, kAlarm, en, 0.48f); }
void play_heart_sound(bool en, HeartSoundKind k) { trigger(2, kH0 + (static_cast<int>(k) % 6), en, 0.78f); }
void play_lung_sound(bool en, LungSoundKind k)   { trigger(2, kL0 + (static_cast<int>(k) % 6), en, 0.78f); }

} // namespace audio
} // namespace medsim3ds
#else
namespace medsim3ds {
namespace audio {
void init() {}
void exit() {}
void play_tick(bool) {}
void play_confirm(bool) {}
void play_error(bool) {}
void play_alarm(bool) {}
void play_heart_sound(bool, HeartSoundKind) {}
void play_lung_sound(bool, LungSoundKind) {}
} // namespace audio
} // namespace medsim3ds
#endif
