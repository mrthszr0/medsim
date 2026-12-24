#pragma once

#include "../core/sim_models.hpp"

#include <cstdint>
#include <string>

namespace medsim3ds {
namespace net {

enum class ReqKind : uint8_t {
    None = 0,
    TestPing,
    OpenWorldAction,
    GenerateCase,
    DebriefEval
};

struct GeminiResult {
    bool        ok        = false;
    long        http_code = 0;
    std::string text;       // Extracted candidate text (JSON payload)
    std::string error_msg;  // Clean Turkish user-facing error message
};

void init();
void exit();
bool is_network_ready() noexcept;

// Non-blocking background Gemini API job API (keeps 3DS UI at 60 FPS!)
bool is_busy() noexcept;
ReqKind active_kind() noexcept;

// Start an async request to Gemini API (responseMimeType="application/json")
bool start_async(
    ReqKind kind,
    const std::string& api_key,
    const std::string& model_name,
    const std::string& system_prompt,
    const std::string& user_prompt,
    bool ssl_verify,
    int max_tokens = 1400
);

// Poll completion on main UI loop; returns true once when job finishes!
bool poll_result(ReqKind& out_kind, GeminiResult& out_res);

// Synchronous helper (used internally by worker thread & host unit tests)
GeminiResult call_gemini_sync(
    const std::string& api_key,
    const std::string& model_name,
    const std::string& system_prompt,
    const std::string& user_prompt,
    bool ssl_verify,
    int max_tokens = 1400
);

// Helper: choose Gemini model string based on user ApiProfile & request type
inline const char* choose_model(ApiProfile prof, bool heavy_task) noexcept {
    if (prof == ApiProfile::FullPro)   return "gemini-2.5-pro";
    if (prof == ApiProfile::FullFlash) return "gemini-2.5-flash";
    return heavy_task ? "gemini-2.5-pro" : "gemini-2.5-flash";
}

#ifndef __3DS__
// Host unit-test hook to inject deterministic mock Gemini JSON responses!
using MockHandler = GeminiResult(*)(const std::string& model, const std::string& sys, const std::string& usr);
void set_host_mock(MockHandler fn);
#endif

} // namespace net
} // namespace medsim3ds
