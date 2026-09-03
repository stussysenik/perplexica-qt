#include <format>
#include "perplexica/search/searxng.h"

#include <nlohmann/json.hpp>

#include <sstream>

#include "perplexica/log.h"

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string kindToCategory(SourceKind k) {
    switch (k) {
        case SourceKind::Reddit:   return "reddit";
        case SourceKind::Academic: return "science";
        case SourceKind::Video:    return "videos";
        case SourceKind::Image:    return "images";
        case SourceKind::News:     return "news";
        default:                   return "general";
    }
}

std::string curlEscape(std::string const& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' ||
            c == '.' || c == '~') {
            out += c;
        } else if (c == ' ') {
            out += '+';
        } else {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "%%%02X",
                          static_cast<unsigned char>(c));
            out += buf;
        }
    }
    return out;
}

std::string join(std::vector<SourceKind> const& kinds) {
    std::ostringstream oss;
    for (std::size_t i = 0; i < kinds.size(); ++i) {
        if (i) oss << ",";
        oss << kindToCategory(kinds[i]);
    }
    return oss.str();
}

} // namespace

SearxNGClient::SearxNGClient(std::string baseUrl)
    : baseUrl_(std::move(baseUrl)) {}

std::vector<Source> SearxNGClient::search(SearchQuery const& q) {
    std::string url = baseUrl_ + "/search?format=json";
    url += "&q=" + curlEscape(q.query);
    url += "&pageno=" + std::to_string(q.pageNo);
    url += "&language=" + q.language;
    if (!q.categories.empty())
        url += "&categories=" + join(q.categories);

    HttpConfig cfg;
    cfg.headers["Accept"] = "application/json";
    cfg.timeoutMs = 30000;

    auto res = http_.post(url, "", cfg);
    if (!res.ok()) {
        perplexica::error(std::format("[searxng] search failed: {}",
            res.error.empty() ? "HTTP " + std::to_string(res.status) : res.error));
        return {};
    }

    std::vector<Source> out;
    try {
        auto j = json::parse(res.body);
        for (std::size_t i = 0; i < j.at("results").size(); ++i) {
            auto const& r = j.at("results")[i];
            Source s;
            s.id = std::to_string(i);
            s.title = r.value("title", "");
            s.url = r.value("url", "");
            s.snippet = r.value("content", "");
            s.favicon = r.value("favicon", "");
            out.push_back(std::move(s));
        }
    } catch (std::exception const& e) {
        perplexica::error(std::format("[searxng] parse error: {}", e.what()));
    }

    perplexica::info(std::format("[searxng] '{}' → {} sources", q.query, out.size()));
    return out;
}

bool SearxNGClient::ping() {
    HttpConfig cfg;
    cfg.timeoutMs = 5000;
    auto res = http_.post(baseUrl_ + "/healthz", "", cfg);
    if (!res.ok()) {
        // fallback: just hit the root
        res = http_.post(baseUrl_ + "/", "", cfg);
    }
    return res.status > 0;
}

} // namespace perplexica
