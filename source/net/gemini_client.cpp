#include "gemini_client.hpp"
#include "../core/json_util.hpp"
#include "../core/utf8_sanitize.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

#ifdef __3DS__
#include <3ds.h>
#include <curl/curl.h>
#include <malloc.h>
#endif

namespace medsim3ds {
namespace net {

namespace {

constexpr size_t kSocBufSize   = 0x100000u; // 1 MB aligned socket buffer
constexpr size_t kMaxRespBytes = 131072u;   // 128 KB safety cap for Old 3DS RAM

bool g_net_ready = false;

struct JobPacket {
    ReqKind     kind       = ReqKind::None;
    std::string api_key;
    std::string model;
    std::string sys_prompt;
    std::string usr_prompt;
    bool        ssl_verify = true;
    int         max_tokens = 1400;
};

#ifdef __3DS__
u32*      g_soc_buf   = nullptr;
LightLock g_lock{};
Thread    g_worker    = nullptr;
bool      g_busy      = false;
bool      g_has_res   = false;
ReqKind   g_active_k  = ReqKind::None;
ReqKind   g_done_k    = ReqKind::None;
GeminiResult g_res{};
JobPacket    g_job{};

size_t curl_write_cb(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* buf = static_cast<std::string*>(userdata);
    size_t bytes = size * nmemb;
    if (buf->size() + bytes > kMaxRespBytes) {
        size_t avail = (kMaxRespBytes > buf->size()) ? (kMaxRespBytes - buf->size()) : 0u;
        if (avail > 0) buf->append(ptr, avail);
        return 0; // Abort safely instead of OOM
    }
    buf->append(ptr, bytes);
    return bytes;
}

void worker_entry(void* /*arg*/) {
    JobPacket local{};
    LightLock_Lock(&g_lock);
    local = g_job;
    LightLock_Unlock(&g_lock);

    GeminiResult res = call_gemini_sync(local.api_key, local.model, local.sys_prompt,
                                        local.usr_prompt, local.ssl_verify, local.max_tokens);

    LightLock_Lock(&g_lock);
    g_res     = res;
    g_done_k  = local.kind;
    g_has_res = true;
    g_busy    = false;
    g_active_k= ReqKind::None;
    LightLock_Unlock(&g_lock);
}
#else
MockHandler  g_host_mock = nullptr;
bool         g_busy      = false;
bool         g_has_res   = false;
ReqKind      g_active_k  = ReqKind::None;
ReqKind      g_done_k    = ReqKind::None;
GeminiResult g_res{};
#endif

std::string build_gemini_body(const std::string& sys_prompt, const std::string& usr_prompt, int max_tokens) {
    std::ostringstream os;
    os << "{\"systemInstruction\":{\"parts\":[{\"text\":" << json::escape_str(sys_prompt) << "}]},"
       << "\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":" << json::escape_str(usr_prompt) << "}]}],"
       << "\"generationConfig\":{\"temperature\":0.65,\"maxOutputTokens\":" << max_tokens
       << ",\"responseMimeType\":\"application/json\"}}";
    return os.str();
}

bool extract_gemini_text(const std::string& raw_body, std::string& out_text, std::string& out_err) {
    json::Value root;
    if (!json::parse_object_tolerant(raw_body, root)) {
        out_err = "API yanıtı JSON olarak çözülemedi.";
        return false;
    }
    if (const json::Value* err = root.get("error")) {
        std::string msg = err->get_clean_str("message", "API hatası", 140);
        out_err = "Gemini Hata: " + msg;
        return false;
    }
    const json::Value* cands = root.get("candidates");
    if (!cands || cands->type != json::Value::Type::Array || cands->arr.empty()) {
        out_err = "Gemini boş yanıt döndürdü (güvenlik/kota filtresi).";
        return false;
    }
    const json::Value* content = cands->arr[0].get("content");
    const json::Value* parts   = content ? content->get("parts") : nullptr;
    if (!parts || parts->type != json::Value::Type::Array || parts->arr.empty()) {
        out_err = "Gemini yanıt parçası eksik.";
        return false;
    }
    std::string combined;
    for (const auto& pt : parts->arr) {
        std::string t = pt.get_str("text", "");
        if (!t.empty()) combined += t;
    }
    if (combined.empty()) {
        out_err = "Gemini metin alanı boş döndü.";
        return false;
    }
    out_text = combined;
    return true;
}

} // namespace

void init() {
#ifdef __3DS__
    LightLock_Init(&g_lock);
    g_soc_buf = static_cast<u32*>(memalign(0x1000, kSocBufSize));
    if (g_soc_buf) {
        if (R_SUCCEEDED(socInit(g_soc_buf, kSocBufSize))) {
            curl_global_init(CURL_GLOBAL_DEFAULT);
            g_net_ready = true;
        } else {
            free(g_soc_buf);
            g_soc_buf = nullptr;
        }
    }
#else
    g_net_ready = true;
#endif
}

void exit() {
#ifdef __3DS__
    if (g_worker) {
        threadJoin(g_worker, U64_MAX);
        threadFree(g_worker);
        g_worker = nullptr;
    }
    if (g_net_ready) {
        curl_global_cleanup();
        socExit();
        g_net_ready = false;
    }
    if (g_soc_buf) {
        free(g_soc_buf);
        g_soc_buf = nullptr;
    }
#else
    g_net_ready = false;
#endif
}

bool is_network_ready() noexcept { return g_net_ready; }

bool is_busy() noexcept {
#ifdef __3DS__
    LightLock_Lock(&g_lock);
    bool b = g_busy;
    LightLock_Unlock(&g_lock);
    return b;
#else
    return g_busy;
#endif
}

ReqKind active_kind() noexcept {
#ifdef __3DS__
    LightLock_Lock(&g_lock);
    ReqKind k = g_active_k;
    LightLock_Unlock(&g_lock);
    return k;
#else
    return g_active_k;
#endif
}

GeminiResult call_gemini_sync(
    const std::string& api_key,
    const std::string& model_name,
    const std::string& system_prompt,
    const std::string& user_prompt,
    bool ssl_verify,
    int max_tokens
) {
    GeminiResult out{};
    if (api_key.empty()) {
        out.error_msg = "API anahtarı eksik! Ayarlar'dan veya api_key.txt ile gir.";
        return out;
    }

#ifdef __3DS__
    if (!g_net_ready) {
        out.error_msg = "3DS ağ servisi (socInit) başlatılamadı. Wi-Fi açık mı?";
        return out;
    }
    CURL* curl = curl_easy_init();
    if (!curl) {
        out.error_msg = "libcurl oturumu açılamadı.";
        return out;
    }

    std::string url = "https://generativelanguage.googleapis.com/v1beta/models/" +
                      model_name + ":generateContent?key=" + api_key;
    std::string body = build_gemini_body(system_prompt, user_prompt, max_tokens);
    std::string resp;
    resp.reserve(4096);

    struct curl_slist* hdrs = nullptr;
    hdrs = curl_slist_append(hdrs, "Content-Type: application/json; charset=utf-8");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 45L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "MedSim3DS/1.0");

    if (ssl_verify) {
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
        curl_easy_setopt(curl, CURLOPT_CAINFO, "romfs:/certs/gts_roots.pem");
    } else {
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    }

    CURLcode rc = curl_easy_perform(curl);
    long code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
    out.http_code = code;

    curl_slist_free_all(hdrs);
    curl_easy_cleanup(curl);

    if (rc != CURLE_OK) {
        if (rc == CURLE_COULDNT_RESOLVE_HOST || rc == CURLE_COULDNT_CONNECT) {
            out.error_msg = "İnternet bağlantısı yok — 3DS Wi-Fi ayarını kontrol et!";
        } else if (rc == CURLE_OPERATION_TIMEDOUT) {
            out.error_msg = "Gemini yanıt süresi doldu (zaman aşımı). Tekrar dene!";
        } else if (rc == CURLE_PEER_FAILED_VERIFICATION || rc == CURLE_SSL_CACERT_BADFILE) {
            out.error_msg = "TLS sertifika hatası! 3DS tarihini kontrol et veya SSL ayarını aç/kapat.";
        } else {
            char eb[96];
            std::snprintf(eb, sizeof(eb), "Ağ hatası (CURL %d): Tekrar dene.", static_cast<int>(rc));
            out.error_msg = eb;
        }
        return out;
    }

    if (code == 400) { out.error_msg = "HTTP 400: Geçersiz istek veya API anahtarı biçimi."; return out; }
    if (code == 401 || code == 403) { out.error_msg = "HTTP 401/403: Gemini API anahtarı geçersiz veya yetkisiz!"; return out; }
    if (code == 404) { out.error_msg = "HTTP 404: Seçili Gemini modeli bulunamadı (Flash/Pro değiştir)."; return out; }
    if (code == 429) { out.error_msg = "HTTP 429: API kota/hız limiti aşıldı. 10 sn bekle!"; return out; }
    if (code >= 500) { out.error_msg = "HTTP 5xx: Google Gemini sunucusu geçici meşgul."; return out; }

    if (extract_gemini_text(resp, out.text, out.error_msg)) {
        out.ok = true;
    }
    return out;
#else
    (void)ssl_verify;
    (void)max_tokens;
    std::string body = build_gemini_body(system_prompt, user_prompt, max_tokens);
    (void)body;
    if (g_host_mock) {
        GeminiResult mr = g_host_mock(model_name, system_prompt, user_prompt);
        if (mr.ok && !mr.text.empty()) {
            // If mock returned full Gemini API envelope, unwrap it; otherwise treat as direct JSON text!
            std::string unwrapped, err;
            if (mr.text.find("\"candidates\"") != std::string::npos) {
                if (extract_gemini_text(mr.text, unwrapped, err)) mr.text = unwrapped;
                else { mr.ok = false; mr.error_msg = err; }
            }
        }
        return mr;
    }
    out.error_msg = "Host test ortamında mock işleyici atanmadı.";
    return out;
#endif
}

bool start_async(
    ReqKind kind,
    const std::string& api_key,
    const std::string& model_name,
    const std::string& system_prompt,
    const std::string& user_prompt,
    bool ssl_verify,
    int max_tokens
) {
#ifdef __3DS__
    LightLock_Lock(&g_lock);
    if (g_busy) { LightLock_Unlock(&g_lock); return false; }
    if (g_worker) {
        threadJoin(g_worker, U64_MAX);
        threadFree(g_worker);
        g_worker = nullptr;
    }
    g_job = JobPacket{kind, api_key, model_name, system_prompt, user_prompt, ssl_verify, max_tokens};
    g_busy     = true;
    g_has_res  = false;
    g_active_k = kind;
    LightLock_Unlock(&g_lock);

    s32 prio = 0x30;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    g_worker = threadCreate(worker_entry, nullptr, 64 * 1024, prio - 1, -2, false);
    if (!g_worker) {
        LightLock_Lock(&g_lock);
        g_busy = false;
        g_active_k = ReqKind::None;
        g_res = GeminiResult{false, 0, "", "Arka plan iş parçacığı başlatılamadı."};
        g_done_k = kind;
        g_has_res = true;
        LightLock_Unlock(&g_lock);
        return false;
    }
    return true;
#else
    if (g_busy) return false;
    g_busy     = true;
    g_active_k = kind;
    g_res      = call_gemini_sync(api_key, model_name, system_prompt, user_prompt, ssl_verify, max_tokens);
    g_done_k   = kind;
    g_has_res  = true;
    g_busy     = false;
    g_active_k = ReqKind::None;
    return true;
#endif
}

bool poll_result(ReqKind& out_kind, GeminiResult& out_res) {
#ifdef __3DS__
    LightLock_Lock(&g_lock);
    if (!g_has_res) { LightLock_Unlock(&g_lock); return false; }
    out_kind  = g_done_k;
    out_res   = g_res;
    g_has_res = false;
    LightLock_Unlock(&g_lock);
    return true;
#else
    if (!g_has_res) return false;
    out_kind  = g_done_k;
    out_res   = g_res;
    g_has_res = false;
    return true;
#endif
}

#ifndef __3DS__
void set_host_mock(MockHandler fn) { g_host_mock = fn; }
#endif

} // namespace net
} // namespace medsim3ds
