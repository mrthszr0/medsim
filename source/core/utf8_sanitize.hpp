#pragma once

#include <cstdint>
#include <string>

namespace medsim3ds {
namespace text {

inline bool is_atlas_cp(uint32_t cp) noexcept {
    if (cp >= 0x20u && cp <= 0x7Eu) return true;
    switch (cp) {
        case 0x00A7u: case 0x00B0u: case 0x00B1u: case 0x00B2u: case 0x00B3u:
        case 0x00B7u: case 0x00C7u: case 0x00D6u: case 0x00D7u: case 0x00DCu:
        case 0x00DFu: case 0x00E7u: case 0x00F6u: case 0x00FCu:
        case 0x011Eu: case 0x011Fu: case 0x0130u: case 0x0131u: case 0x015Eu: case 0x015Fu:
        case 0x2013u: case 0x2014u: case 0x2022u: case 0x2026u:
        case 0x2190u: case 0x2191u: case 0x2192u: case 0x2193u: case 0x2194u:
        case 0x2248u: case 0x2264u: case 0x2265u:
        case 0x25A0u: case 0x25B2u: case 0x25B6u: case 0x25BCu: case 0x25C0u:
        case 0x2713u: case 0x2715u:
            return true;
        default:
            return false;
    }
}

inline void append_utf8(std::string& out, uint32_t cp) {
    if (cp < 0x80u) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800u) {
        out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp < 0x10000u) {
        out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}

// Converts any UTF-8 string (including arbitrary Gemini AI output) into 100% 3DS 134-glyph safe text!
inline std::string sanitize_for_3ds(const std::string& in, size_t max_bytes = 0) {
    std::string out;
    out.reserve(in.size());
    size_t i = 0;
    const size_t n = in.size();
    while (i < n) {
        uint8_t c0 = static_cast<uint8_t>(in[i]);
        uint32_t cp = 0;
        size_t adv = 1;
        if (c0 < 0x80u) {
            cp = c0;
        } else if ((c0 & 0xE0u) == 0xC0u && i + 1 < n) {
            cp = ((c0 & 0x1Fu) << 6) | (static_cast<uint8_t>(in[i + 1]) & 0x3Fu);
            adv = 2;
        } else if ((c0 & 0xF0u) == 0xE0u && i + 2 < n) {
            cp = ((c0 & 0x0Fu) << 12) | ((static_cast<uint8_t>(in[i + 1]) & 0x3Fu) << 6) |
                 (static_cast<uint8_t>(in[i + 2]) & 0x3Fu);
            adv = 3;
        } else if ((c0 & 0xF8u) == 0xF0u && i + 3 < n) {
            cp = ((c0 & 0x07u) << 18) | ((static_cast<uint8_t>(in[i + 1]) & 0x3Fu) << 12) |
                 ((static_cast<uint8_t>(in[i + 2]) & 0x3Fu) << 6) | (static_cast<uint8_t>(in[i + 3]) & 0x3Fu);
            adv = 4;
        } else {
            ++i;
            continue;
        }
        i += adv;

        // Normalize whitespace/newlines to single clean spaces (for wrapped 3DS cards)
        if (cp == '\n' || cp == '\r' || cp == '\t') {
            if (!out.empty() && out.back() != ' ') out.push_back(' ');
            continue;
        }
        if (cp < 0x20u) continue;

        // Strip markdown asterisks/backticks that AI models sometimes emit
        if (cp == '`') continue;

        if (is_atlas_cp(cp)) {
            append_utf8(out, cp);
        } else {
            // Smart mappings for common AI punctuation, Greek, accented Latin & symbols
            switch (cp) {
                case 0x2018u: case 0x2019u: out.push_back('\''); break;
                case 0x201Cu: case 0x201Du: out.push_back('"'); break;
                case 0x2010u: case 0x2011u: case 0x2012u: case 0x2212u: out.push_back('-'); break;
                case 0x00A0u: out.push_back(' '); break;
                case 0x00B5u: case 0x03BCu: out += "mc"; break; // micro -> mc
                case 0x03B2u: out += "beta"; break;
                case 0x03B1u: out += "alfa"; break;
                case 0x2260u: out += "!="; break;
                case 0x00C2u: case 0x00C0u: case 0x00C1u: out.push_back('A'); break;
                case 0x00E2u: case 0x00E0u: case 0x00E1u: out.push_back('a'); break;
                case 0x00C9u: case 0x00C8u: case 0x00CAu: out.push_back('E'); break;
                case 0x00E9u: case 0x00E8u: case 0x00EAu: out.push_back('e'); break;
                case 0x00CEu: case 0x00CDu: out.push_back('I'); break;
                case 0x00EEu: case 0x00EDu: out.push_back('i'); break;
                case 0x00DBu: case 0x00DAu: out.push_back('U'); break;
                case 0x00FBu: case 0x00FAu: out.push_back('u'); break;
                case 0x2705u: case 0x2714u: append_utf8(out, 0x2713u); break; // check
                case 0x274Cu: case 0x2716u: append_utf8(out, 0x2715u); break; // cross
                default: break; // Drop emojis & unsupported symbols cleanly
            }
        }
        if (max_bytes > 0 && out.size() >= max_bytes) break;
    }

    // Trim leading/trailing whitespace
    while (!out.empty() && out.front() == ' ') out.erase(0, 1);
    while (!out.empty() && out.back() == ' ')  out.pop_back();
    return out;
}

} // namespace text
} // namespace medsim3ds
