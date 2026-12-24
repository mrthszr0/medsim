#pragma once

#include "utf8_sanitize.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace medsim3ds {
namespace json {

struct Value {
    enum class Type : uint8_t { Null, Bool, Number, String, Array, Object };
    Type   type = Type::Null;
    bool   b    = false;
    double num  = 0.0;
    std::string str;
    std::vector<Value> arr;
    std::vector<std::pair<std::string, Value>> obj;

    const Value* get(const std::string& key) const noexcept {
        if (type != Type::Object) return nullptr;
        for (const auto& kv : obj) {
            if (kv.first == key) return &kv.second;
        }
        return nullptr;
    }
    int get_int(const std::string& key, int def = 0) const noexcept {
        const Value* v = get(key);
        if (!v) return def;
        if (v->type == Type::Number) return static_cast<int>(std::lround(v->num));
        if (v->type == Type::String && !v->str.empty()) return std::atoi(v->str.c_str());
        return def;
    }
    double get_num(const std::string& key, double def = 0.0) const noexcept {
        const Value* v = get(key);
        if (!v) return def;
        if (v->type == Type::Number) return v->num;
        if (v->type == Type::String && !v->str.empty()) return std::atof(v->str.c_str());
        return def;
    }
    bool get_bool(const std::string& key, bool def = false) const noexcept {
        const Value* v = get(key);
        if (!v) return def;
        if (v->type == Type::Bool) return v->b;
        if (v->type == Type::Number) return v->num != 0.0;
        if (v->type == Type::String) return (v->str == "true" || v->str == "1");
        return def;
    }
    std::string get_str(const std::string& key, const std::string& def = "") const {
        const Value* v = get(key);
        if (!v || v->type != Type::String) return def;
        return v->str;
    }
    std::string get_clean_str(const std::string& key, const std::string& def = "", size_t max_bytes = 0) const {
        const Value* v = get(key);
        if (!v || v->type != Type::String) return text::sanitize_for_3ds(def, max_bytes);
        return text::sanitize_for_3ds(v->str, max_bytes);
    }
};

class Parser {
public:
    explicit Parser(const std::string& src) : s_(src) {}

    bool parse(Value& out) {
        skip_ws();
        if (!parse_val(out, 0)) return false;
        skip_ws();
        return true;
    }

private:
    const std::string& s_;
    size_t pos_ = 0;

    void skip_ws() {
        while (pos_ < s_.size()) {
            unsigned char c = static_cast<unsigned char>(s_[pos_]);
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') ++pos_;
            else break;
        }
    }
    bool match(char c) {
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == c) { ++pos_; return true; }
        return false;
    }
    static int hex_val(char c) noexcept {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
        if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
        return -1;
    }
    bool parse_str(std::string& out) {
        skip_ws();
        if (pos_ >= s_.size() || s_[pos_] != '"') return false;
        ++pos_;
        out.clear();
        while (pos_ < s_.size()) {
            char c = s_[pos_++];
            if (c == '"') return true;
            if (c == '\\' && pos_ < s_.size()) {
                char e = s_[pos_++];
                switch (e) {
                    case '"':  out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/'); break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    case 'u':
                        if (pos_ + 4 <= s_.size()) {
                            int h0 = hex_val(s_[pos_]), h1 = hex_val(s_[pos_ + 1]);
                            int h2 = hex_val(s_[pos_ + 2]), h3 = hex_val(s_[pos_ + 3]);
                            if (h0 >= 0 && h1 >= 0 && h2 >= 0 && h3 >= 0) {
                                uint32_t cp = static_cast<uint32_t>((h0 << 12) | (h1 << 8) | (h2 << 4) | h3);
                                pos_ += 4;
                                // Skip surrogate pair second half gracefully
                                if (cp >= 0xD800u && cp <= 0xDBFFu && pos_ + 6 <= s_.size() &&
                                    s_[pos_] == '\\' && s_[pos_ + 1] == 'u') {
                                    pos_ += 6;
                                } else {
                                    text::append_utf8(out, cp);
                                }
                            }
                        }
                        break;
                    default: out.push_back(e); break;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }
    bool parse_val(Value& out, int depth) {
        if (depth > 24) return false;
        skip_ws();
        if (pos_ >= s_.size()) return false;
        char c = s_[pos_];
        if (c == '"') { out.type = Value::Type::String; return parse_str(out.str); }
        if (c == '{') {
            ++pos_;
            out.type = Value::Type::Object;
            out.obj.clear();
            if (match('}')) return true;
            for (;;) {
                std::string k;
                if (!parse_str(k) || !match(':')) return false;
                Value v;
                if (!parse_val(v, depth + 1)) return false;
                out.obj.emplace_back(std::move(k), std::move(v));
                if (match('}')) return true;
                if (!match(',')) return false;
                if (match('}')) return true; // Tolerate trailing comma from LLM!
            }
        }
        if (c == '[') {
            ++pos_;
            out.type = Value::Type::Array;
            out.arr.clear();
            if (match(']')) return true;
            for (;;) {
                Value elem;
                if (!parse_val(elem, depth + 1)) return false;
                out.arr.push_back(std::move(elem));
                if (match(']')) return true;
                if (!match(',')) return false;
                if (match(']')) return true;
            }
        }
        if (s_.compare(pos_, 4, "true") == 0)  { pos_ += 4; out.type = Value::Type::Bool; out.b = true; return true; }
        if (s_.compare(pos_, 5, "false") == 0) { pos_ += 5; out.type = Value::Type::Bool; out.b = false; return true; }
        if (s_.compare(pos_, 4, "null") == 0)  { pos_ += 4; out.type = Value::Type::Null; return true; }
        if (c == '-' || (c >= '0' && c <= '9')) {
            size_t st = pos_;
            if (s_[pos_] == '-') ++pos_;
            while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') ++pos_;
            if (pos_ < s_.size() && s_[pos_] == '.') {
                ++pos_;
                while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') ++pos_;
            }
            if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E')) {
                ++pos_;
                if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-')) ++pos_;
                while (pos_ < s_.size() && s_[pos_] >= '0' && s_[pos_] <= '9') ++pos_;
            }
            if (pos_ == st || (pos_ == st + 1 && s_[st] == '-')) return false;
            out.type = Value::Type::Number;
            out.num  = std::strtod(s_.substr(st, pos_ - st).c_str(), nullptr);
            if (!std::isfinite(out.num)) out.num = 0.0;
            return true;
        }
        return false;
    }
};

// Extracts JSON object even if wrapped in markdown ```json ... ``` fences or leading prose!
inline bool parse_object_tolerant(const std::string& raw, Value& out) {
    size_t first = raw.find('{');
    size_t last  = raw.rfind('}');
    if (first == std::string::npos || last == std::string::npos || last <= first) return false;
    std::string sub = raw.substr(first, last - first + 1);
    Parser p(sub);
    return p.parse(out) && out.type == Value::Type::Object;
}

inline std::string escape_str(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    out.push_back('"');
    for (unsigned char c : s) {
        if (c == '"')       out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20u) continue;
        else                out.push_back(static_cast<char>(c));
    }
    out.push_back('"');
    return out;
}

} // namespace json
} // namespace medsim3ds
