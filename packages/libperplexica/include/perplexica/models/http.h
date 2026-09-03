// Thin libcurl wrapper shared by all providers. Supports plain POST and
// streaming POST (newline-delimited JSON / SSE) via callback.

#pragma once

#include <functional>
#include <string>
#include <unordered_map>

namespace perplexica {

struct HttpResponse {
    long status{0};
    std::string body;
    std::string error;
    [[nodiscard]] bool ok() const { return status >= 200 && status < 300 && error.empty(); }
};

// Called per line of a streaming response (NDJSON or SSE data: lines).
using StreamLineCallback = std::function<void(std::string const& line)>;

struct HttpConfig {
    long timeoutMs{60000};
    long connectTimeoutMs{10000};
    std::unordered_map<std::string, std::string> headers;
};

class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    [[nodiscard]] HttpResponse post(std::string const& url,
                                    std::string const& body,
                                    HttpConfig const& cfg = {});

    // Streams response line-by-line. Returns when stream closes or on error.
    [[nodiscard]] HttpResponse
    postStream(std::string const& url,
               std::string const& body,
               StreamLineCallback onLine,
               HttpConfig const& cfg = {});

private:
    struct Impl;
    Impl* impl_;
};

} // namespace perplexica
