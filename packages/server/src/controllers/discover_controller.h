// Discover controller — GET /api/discover returns trending topics/news.
// Fetches from SearxNG's news category and formats as discover cards.

#pragma once

#include "perplexica/search/searxng.h"
#include "perplexica/types.h"

#include <string>

namespace perplexica {

class DiscoverController {
public:
    explicit DiscoverController(std::string searxngUrl);

    [[nodiscard]] std::string handle();

private:
    SearxNGClient searcher_;
};

} // namespace perplexica
