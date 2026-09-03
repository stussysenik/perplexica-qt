// Web scraper — fetches a URL and extracts readable text content.
// Lightweight HTML→text extraction (no full browser). Strips tags,
// scripts, styles, normalizes whitespace.

#pragma once

#include "perplexica/models/http.h"

#include <string>
#include <vector>

namespace perplexica {

struct ScrapedPage {
    std::string url;
    std::string title;
    std::string text;       // extracted readable content
    std::string error;
    long        status{0};
    [[nodiscard]] bool ok() const { return status >= 200 && status < 300 && error.empty(); }
};

class Scraper {
public:
    Scraper() = default;

    [[nodiscard]] ScrapedPage scrape(std::string const& url);

    // Batch scrape — returns pages in order, best-effort.
    [[nodiscard]] std::vector<ScrapedPage>
    scrapeMany(std::vector<std::string> const& urls);

private:
    HttpClient http_;
    [[nodiscard]] static std::string extractTitle(std::string_view html);
    [[nodiscard]] static std::string htmlToText(std::string_view html);
};

} // namespace perplexica
