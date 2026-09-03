#include <format>
#include "perplexica/search/scraper.h"

#include <algorithm>
#include <cctype>
#include <regex>

#include "perplexica/log.h"

namespace perplexica {

namespace {

// Minimal HTML entity decode for the common ones.
std::string decodeEntities(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '&' && i + 3 < s.size()) {
            std::size_t semi = s.find(';', i);
            if (semi != std::string_view::npos && semi - i <= 7) {
                auto ent = s.substr(i + 1, semi - i - 1);
                if (ent == "amp") out += '&', i = semi;
                else if (ent == "lt") out += '<', i = semi;
                else if (ent == "gt") out += '>', i = semi;
                else if (ent == "quot") out += '"', i = semi;
                else if (ent == "apos") out += '\'', i = semi;
                else if (ent.starts_with("#")) {
                    int c = std::stoi(std::string(ent.substr(1)));
                    out += static_cast<char>(c);
                    i = semi;
                } else out += s[i];
            } else out += s[i];
        } else out += s[i];
    }
    return out;
}

} // namespace

std::string Scraper::extractTitle(std::string_view html) {
    static const std::regex re("<title[^>]*>([\\s\\S]*?)</title>",
                               std::regex::icase);
    std::match_results<std::string_view::const_iterator> m;
    if (std::regex_search(html.begin(), html.end(), m, re))
        return decodeEntities(m[1].str());
    return "";
}

std::string Scraper::htmlToText(std::string_view html) {
    std::string text;
    text.reserve(html.size() / 4);

    bool inTag = false;
    bool inScript = false;
    bool inStyle = false;
    char lastChar = 0;

    for (std::size_t i = 0; i < html.size(); ++i) {
        char c = html[i];

        // Detect <script> / <style> blocks and skip them entirely.
        if (!inTag && html.substr(i, 7) == "<script") inScript = true;
        if (!inTag && html.substr(i, 6) == "<style") inStyle = true;
        if (inScript && html.substr(i, 9) == "</script>") { inScript = false; i += 8; continue; }
        if (inStyle && html.substr(i, 8) == "</style>") { inStyle = false; i += 7; continue; }
        if (inScript || inStyle) continue;

        if (c == '<') { inTag = true; continue; }
        if (c == '>') { inTag = false; continue; }
        if (inTag) continue;

        // Block-level tags → newline.
        text += c;
    }

    // Decode entities.
    text = decodeEntities(text);

    // Collapse whitespace.
    std::string collapsed;
    collapsed.reserve(text.size());
    bool prevSpace = false;
    for (char c : text) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!prevSpace) collapsed += ' ';
            prevSpace = true;
        } else {
            collapsed += c;
            prevSpace = false;
        }
    }

    // Trim.
    auto start = collapsed.find_first_not_of(' ');
    if (start == std::string::npos) return "";
    auto end = collapsed.find_last_not_of(' ');
    return collapsed.substr(start, end - start + 1);
}

ScrapedPage Scraper::scrape(std::string const& url) {
    ScrapedPage page;
    page.url = url;

    HttpConfig cfg;
    cfg.headers["User-Agent"] =
        "Mozilla/5.0 (compatible; Perplexica/1.0; +https://github.com/perplexica)";
    cfg.headers["Accept"] = "text/html,application/xhtml+xml";
    cfg.timeoutMs = 15000;

    auto res = http_.post(url, "", cfg);
    page.status = res.status;
    if (!res.ok()) {
        page.error = res.error.empty() ? "HTTP " + std::to_string(res.status) : res.error;
        perplexica::warn(std::format("[scrape] {} failed: {}", url, page.error));
        return page;
    }

    page.title = extractTitle(res.body);
    page.text = htmlToText(res.body);

    perplexica::info(std::format("[scrape] {} → {} chars", url, page.text.size()));
    return page;
}

std::vector<ScrapedPage>
Scraper::scrapeMany(std::vector<std::string> const& urls) {
    std::vector<ScrapedPage> out;
    out.reserve(urls.size());
    for (auto const& u : urls) out.push_back(scrape(u));
    return out;
}

} // namespace perplexica
