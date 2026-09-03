#include <format>
#include "perplexica/agents/search_agent.h"
#include "perplexica/models/registry.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <future>
#include <sstream>

#include "perplexica/log.h"

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string genId(std::string_view prefix) {
    static thread_local uint64_t counter = 0;
    return std::string(prefix) + "_" + std::to_string(++counter) +
           "_" + std::to_string(
               std::chrono::steady_clock::now().time_since_epoch().count());
}

std::string formatSources(std::vector<Source> const& sources) {
    std::ostringstream oss;
    for (std::size_t i = 0; i < sources.size(); ++i) {
        auto const& s = sources[i];
        oss << "[^" << (i + 1) << "^] " << s.title << "\n"
            << s.url << "\n" << s.snippet << "\n\n";
    }
    return oss.str();
}

std::string formatHistory(std::vector<Message> const& history) {
    std::ostringstream oss;
    for (auto const& m : history) {
        oss << (m.role == MessageRole::Human ? "User" : "Assistant")
            << ": " << m.content << "\n\n";
    }
    return oss.str();
}

// Simple query optimization — expand based on optimization mode.
std::string optimizeQuery(std::string const& query, OptimizationMode mode) {
    switch (mode) {
        case OptimizationMode::Speed:
            return query; // direct, no expansion
        case OptimizationMode::Balanced:
            return query;
        case OptimizationMode::Quality:
            return query + " (provide comprehensive, detailed analysis)";
    }
    return query;
}

} // namespace

SearchAgent::SearchAgent(SearchConfig config)
    : config_(std::move(config)), searcher_(std::move(config.searxngUrl)) {}

int SearchAgent::searchLimit() const {
    switch (config_.mode) {
        case OptimizationMode::Speed:    return 3;
        case OptimizationMode::Balanced: return 5;
        case OptimizationMode::Quality:  return 8;
    }
    return 5;
}

std::string SearchAgent::buildContext(std::vector<Source> const& sources,
                                      std::vector<ScrapedPage> const& pages) const {
    std::ostringstream oss;
    for (std::size_t i = 0; i < pages.size() && i < sources.size(); ++i) {
        oss << "Source [^" << (i + 1) << "^]: " << sources[i].title << "\n"
            << "URL: " << sources[i].url << "\n"
            << pages[i].text.substr(0, 2000) << "\n\n";
    }
    return oss.str();
}

void SearchAgent::searchAsync(std::string const& sessionId,
                              std::string const& query,
                              std::vector<Message> const& history) {
    // Launch on a worker thread so the caller (HTTP handler) returns immediately.
    std::thread([this, sessionId, query, history]() {
        try {
            auto& sm = SessionManager::instance();

            // 1) Emit a "thinking" block.
            Block think;
            think.id = genId("think");
            think.type = BlockType::Think;
            think.content = "Searching for: " + query;
            sm.pushBlock(sessionId, think);

            // 2) Search.
            SearchQuery sq;
            sq.query = optimizeQuery(query, config_.mode);
            sq.categories = config_.sources.empty()
                                ? std::vector<SourceKind>{SourceKind::Web}
                                : config_.sources;
            sq.limit = searchLimit();
            auto sources = searcher_.search(sq);

            if (sources.empty()) {
                sm.updateBlock(sessionId, "answer",
                               "I couldn't find any sources for that query. "
                               "Try rephrasing or check your SearxNG connection.");
                sm.complete(sessionId);
                return;
            }

            // 3) Emit sources block.
            Block srcBlock;
            srcBlock.id = genId("sources");
            srcBlock.type = BlockType::Sources;
            srcBlock.sources = sources;
            sm.pushBlock(sessionId, srcBlock);

            // 4) Scrape top sources for full content (parallel).
            std::vector<std::string> urls;
            for (auto const& s : sources) urls.push_back(s.url);
            auto pages = scraper_.scrapeMany(urls);

            // 5) Build context and call LLM.
            auto context = buildContext(sources, pages);
            auto& prompts = config_.prompts;

            std::string sysPrompt = prompts.get(PromptName::SearchSystem);
            // Replace {{sources}} placeholder.
            auto pos = sysPrompt.find("{{sources}}");
            if (pos != std::string::npos)
                sysPrompt.replace(pos, 11, formatSources(sources));

            std::vector<ChatMessage> messages;
            messages.push_back({MessageRole::Assistant, sysPrompt});
            for (auto const& h : history)
                messages.push_back({h.role, h.content});
            messages.push_back({MessageRole::Human,
                                "Context:\n" + context + "\n\nQuestion: " + query});

            ChatOptions opts;
            opts.model = config_.chatModel;
            opts.messages = std::move(messages);
            opts.temperature = config_.mode == OptimizationMode::Quality ? 0.3 : 0.7;

            auto& model = ModelRegistry::instance().resolve(opts.model);

            // Stream the answer into the session.
            std::string answerBlockId = genId("answer");
            model.chatStream(opts, [&](std::string const& delta, bool done) {
                if (done) {
                    sm.complete(sessionId);
                } else if (!delta.empty()) {
                    sm.updateBlock(sessionId, answerBlockId, delta);
                }
            });

        } catch (std::exception const& e) {
            perplexica::error(std::format("[search_agent] {}", e.what()));
            SessionManager::instance().error(sessionId, e.what());
        }
    }).detach();
}

} // namespace perplexica
