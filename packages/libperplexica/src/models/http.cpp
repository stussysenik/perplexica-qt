#include <format>
#include "perplexica/models/http.h"

#include <curl/curl.h>

#include <mutex>
#include <stdexcept>

#include "perplexica/log.h"

namespace perplexica {

namespace {

std::once_flag gCurlInit;

size_t writeCallback(void* ptr, size_t size, size_t nmemb, std::string* out) {
    out->append(static_cast<char*>(ptr), size * nmemb);
    return size * nmemb;
}

size_t streamCallback(void* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* cb = static_cast<StreamLineCallback*>(userdata);
    std::string chunk(static_cast<char*>(ptr), size * nmemb);
    // Simple line split — providers use NDJSON so this is sufficient.
    static thread_local std::string buf;
    buf += chunk;
    std::size_t pos;
    while ((pos = buf.find('\n')) != std::string::npos) {
        std::string line = buf.substr(0, pos);
        buf.erase(0, pos + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && (*cb)) (*cb)(line);
    }
    return size * nmemb;
}

} // namespace

struct HttpClient::Impl {
    CURL* curl{nullptr};
};

HttpClient::HttpClient() : impl_(new Impl) {
    std::call_once(gCurlInit, [] { curl_global_init(CURL_GLOBAL_ALL); });
    impl_->curl = curl_easy_init();
    if (!impl_->curl) throw std::runtime_error("curl init failed");
}

HttpClient::~HttpClient() {
    if (impl_->curl) curl_easy_cleanup(impl_->curl);
    delete impl_;
}

HttpResponse HttpClient::post(std::string const& url,
                             std::string const& body,
                             HttpConfig const& cfg) {
    HttpResponse res;
    CURL* c = impl_->curl;

    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, cfg.timeoutMs);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, cfg.connectTimeoutMs);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &res.body);

    curl_slist* headers = nullptr;
    for (auto const& [k, v] : cfg.headers) {
        headers = curl_slist_append(headers, (k + ": " + v).c_str());
    }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, headers);

    CURLcode rc = curl_easy_perform(c);
    if (headers) curl_slist_free_all(headers);

    if (rc != CURLE_OK) {
        res.error = curl_easy_strerror(rc);
        perplexica::error(std::format("[http] POST {} failed: {}", url, res.error));
    } else {
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &res.status);
    }
    curl_easy_reset(c);
    return res;
}

HttpResponse HttpClient::postStream(std::string const& url,
                                    std::string const& body,
                                    StreamLineCallback onLine,
                                    HttpConfig const& cfg) {
    HttpResponse res;
    CURL* c = impl_->curl;

    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 0L); // no total timeout for streams
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, cfg.connectTimeoutMs);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, streamCallback);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &onLine);

    curl_slist* headers = nullptr;
    for (auto const& [k, v] : cfg.headers) {
        headers = curl_slist_append(headers, (k + ": " + v).c_str());
    }
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, headers);

    CURLcode rc = curl_easy_perform(c);
    if (headers) curl_slist_free_all(headers);

    if (rc != CURLE_OK) {
        res.error = curl_easy_strerror(rc);
    } else {
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &res.status);
    }
    curl_easy_reset(c);
    return res;
}

} // namespace perplexica
