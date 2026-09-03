// SearchAgent — the core research orchestrator.
// Pipeline: search → scrape sources → synthesize answer via LLM (streaming).
// Emits blocks through the Session event bus.

#pragma once

#include "perplexica/agents/session.h"
#include "perplexica/models/base.h"
#include "perplexica/prompts.h"
#include "perplexica/search/scraper.h"
#include "perplexica/search/searxng.h"
#include "perplexica/types.h"

#include <string>
#include <vector>

namespace perplexica {

struct SearchConfig {
    ModelRef              chatModel;
    ModelRef              embeddingModel;
    OptimizationMode      mode{OptimizationMode::Balanced};
    std::vector<SourceKind> sources;
    std::string           searxngUrl{"http://localhost:8080"};
    PromptLibrary         prompts;
};

class SearchAgent {
public:
    explicit SearchAgent(SearchConfig config);

    // Run the full research pipeline. Non-blocking — returns immediately;
    // results stream through the session callbacks.
    void searchAsync(std::string const& sessionId,
                     std::string const& query,
                     std::vector<Message> const& history);

private:
    SearchConfig config_;
    SearxNGClient searcher_;
    Scraper scraper_;

    [[nodiscard]] int searchLimit() const;
    [[nodiscard]] std::string buildContext(std::vector<Source> const& sources,
                                            std::vector<ScrapedPage> const& pages) const;
};

} // namespace perplexica
