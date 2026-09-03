#include "controllers/discover_controller.h"

#include <nlohmann/json.hpp>

namespace perplexica {

using json = nlohmann::json;

DiscoverController::DiscoverController(std::string searxngUrl)
    : searcher_(std::move(searxngUrl)) {}

std::string DiscoverController::handle() {
    SearchQuery q;
    q.query = "trending news today";
    q.categories = {SourceKind::News};
    q.limit = 10;

    auto sources = searcher_.search(q);

    json items = json::array();
    for (auto const& s : sources) {
        items.push_back({
            {"title", s.title},
            {"url", s.url},
            {"snippet", s.snippet},
            {"favicon", s.favicon},
        });
    }

    return json({{"items", items}}).dump();
}

} // namespace perplexica
