#pragma once

#include "sim_models.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace medsim3ds {
namespace wave {

inline constexpr double kTwoPi = 6.283185307179586;

inline double gauss(double x, double mu, double sig) noexcept {
    double d = (x - mu) / sig;
    return std::exp(-0.5 * d * d);
}

inline const char* lead_name(int idx) noexcept {
    static constexpr const char* kL[12] = {
        "I", "II", "III", "aVR", "aVL", "aVF", "V1", "V2", "V3", "V4", "V5", "V6"
    };
    return kL[((idx % 12) + 12) % 12];
}

// Samples realistic ECG voltage (mV) for any of the 12 leads and 14 RhythmKinds!
inline double sample_ecg_mv(const VitalSigns& v, int lead_idx, double t_sec) noexcept {
    int ld = ((lead_idx % 12) + 12) % 12;
    if (v.rhythm == RhythmKind::Asystole) {
        return 0.015 * std::sin(t_sec * 3.1) + 0.008 * std::cos(t_sec * 7.7);
    }
    if (v.rhythm == RhythmKind::Vfib) {
        double a = 0.52 * std::sin(kTwoPi * 4.7 * t_sec + ld * 0.4)
                 + 0.34 * std::sin(kTwoPi * 6.9 * t_sec + 1.2)
                 + 0.22 * std::cos(kTwoPi * 3.2 * t_sec);
        return a * (0.7 + 0.3 * std::sin(t_sec * 1.4));
    }

    double bpm = std::clamp(static_cast<double>(v.hr), 28.0, 220.0);
    double rr  = 60.0 / bpm;

    // Irregular RR for Atrial Fibrillation
    double cyc_idx = std::floor(t_sec / rr);
    double u = t_sec - cyc_idx * rr;
    if (v.rhythm == RhythmKind::AtrialFib) {
        double jitter = 0.14 * rr * std::sin(cyc_idx * 2.71828 + 0.9);
        u = std::fmod(std::max(0.0, t_sec + jitter), rr);
    }

    // Lead projection gain (aVR inverted, V1 rS, II/V5 tall R)
    static constexpr double kLeadGain[12] = {
        0.72, 1.00, 0.45, -0.82, 0.38, 0.78, -0.45, 0.15, 0.72, 1.05, 1.02, 0.88
    };
    double g = kLeadGain[ld];

    if (v.rhythm == RhythmKind::Vtach) {
        double ph = u / rr;
        double mv = 1.35 * std::sin(kTwoPi * ph) - 0.38 * std::sin(2.0 * kTwoPi * ph);
        return mv * (g >= 0.0 ? 0.95 : -0.90);
    }

    double mv = 0.0;

    // P wave (absent in AF/SVT, dissociated in Complete AVB)
    if (v.rhythm == RhythmKind::AtrialFib) {
        mv += 0.045 * std::sin(kTwoPi * 6.4 * t_sec) + 0.03 * std::cos(kTwoPi * 8.1 * t_sec);
    } else if (v.rhythm == RhythmKind::CompleteAvb) {
        double pu = std::fmod(std::max(0.0, t_sec), 0.78); // Independent atrial ~77 bpm
        mv += 0.16 * gauss(pu, 0.14, 0.028) * (ld == 3 ? -1.0 : 1.0);
    } else if (v.rhythm != RhythmKind::Svt) {
        double p_amp = (v.rhythm == RhythmKind::HyperK) ? 0.04 : 0.15;
        mv += p_amp * gauss(u, 0.14, 0.026) * (ld == 3 ? -1.0 : 1.0);
    }

    // QRS complex
    double qrs_w = (v.rhythm == RhythmKind::HyperK || v.rhythm == RhythmKind::CompleteAvb) ? 0.022 : 0.011;
    double q_amp = -0.12;
    double r_amp =  1.20;
    double s_amp = -0.22;
    if (v.rhythm == RhythmKind::PeS1Q3T3) {
        if (ld == 0) s_amp = -0.58; // S1
        if (ld == 2) q_amp = -0.45; // Q3
    }
    if (ld == 6) { r_amp = 0.32; s_amp = -0.95; } // V1 rS
    mv += (q_amp * gauss(u, 0.275, qrs_w * 0.7)
         + r_amp * gauss(u, 0.300, qrs_w)
         + s_amp * gauss(u, 0.328, qrs_w * 0.85)) * (ld == 6 ? 1.0 : g);

    // ST segment elevation/depression & PR depression
    double st = 0.0;
    if (v.rhythm == RhythmKind::StemiAnt) {
        if (ld >= 6 && ld <= 9) st = 0.34;        // V1-V4 convex ST elevation!
        else if (ld == 1 || ld == 2 || ld == 5) st = -0.14; // Reciprocal II, III, aVF!
    } else if (v.rhythm == RhythmKind::StemiInf) {
        if (ld == 1 || ld == 2 || ld == 5) st = 0.34; // II, III, aVF ST elevation!
        else if (ld == 0 || ld == 4) st = -0.18;      // Reciprocal I, aVL!
    } else if (v.rhythm == RhythmKind::Pericarditis) {
        st = (ld == 3) ? -0.15 : 0.18; // Diffuse concave ST up, aVR down!
        if (ld != 3) mv -= 0.06 * gauss(u, 0.21, 0.032); // PR depression!
    }
    if (st != 0.0) mv += st * gauss(u, 0.385, 0.055);

    // T wave
    double t_amp = 0.30;
    double t_w   = 0.045;
    if (v.rhythm == RhythmKind::HyperK) { t_amp = 0.78; t_w = 0.026; } // Tall peaked tented T!
    else if (v.rhythm == RhythmKind::PeS1Q3T3 && ld == 2) { t_amp = -0.34; } // T3 inversion!
    mv += t_amp * gauss(u, 0.47, t_w) * (ld == 3 ? -1.0 : (ld == 6 ? 0.5 : g));

    return mv;
}

// Live SpO2 Plethysmogram wave (0..1)
inline double sample_pleth(const VitalSigns& v, double t_sec) noexcept {
    if (v.rhythm == RhythmKind::Asystole || v.rhythm == RhythmKind::Vfib || v.sbp < 45) return 0.06;
    double bpm = std::clamp(static_cast<double>(v.hr), 28.0, 210.0);
    double rr  = 60.0 / bpm;
    double ph  = std::fmod(std::max(0.0, t_sec - 0.16 + rr * 10.0), rr) / rr;
    double amp = std::clamp((v.sbp - 45.0) / 80.0, 0.22, 1.0);
    double w = (ph < 0.24) ? std::sin(ph / 0.24 * 3.14159)
                           : (0.36 * std::exp(-(ph - 0.24) * 4.2) + 0.14 * gauss(ph, 0.44, 0.055));
    return std::clamp(w * amp, 0.0, 1.0);
}

} // namespace wave
} // namespace medsim3ds
