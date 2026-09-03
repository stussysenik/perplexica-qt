// SearxNG client — meta-search over any SearxNG instance.
// Returns ranked sources with title/url/snippet/favicon.

#pragma once

#include "perplexica/models/http.h"
#include "perplexica/types.h"

#include <string>
#include <vector>

namespace perplexica {

struct SearchQuery {
    std::string              query;
    std::vector<SourceKind>  categories; // web, reddit, academic, video, news
    int                      limit{10};
    std::string              language{"en"};
    int                      pageNo{1};
};

class SearxNGClient {
public:
    explicit SearxNGClient(std::string baseUrl = "http://localhost:8080");

    [[nodiscard]] std::vector<Source> search(SearchQuery const& q);

    // Health check — is the instance reachable?
    [[nodiscard]] bool ping();

private:
    std::string  baseUrl_;
    HttpClient   http_;
};

} // namespace perplexica
