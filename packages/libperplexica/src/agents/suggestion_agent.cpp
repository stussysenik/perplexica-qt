#include <format>
#include "perplexica/agents/suggestion_agent.h"
#include "perplexica/models/registry.h"

#include <nlohmann/json.hpp>

#include "perplexica/log.h"

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string genId(std::string_view prefix) {
    static thread_local uint64_t counter = 0;
    return std::string(prefix) + "_" + std::to_string(++counter);
}

} // namespace

SuggestionAgent::SuggestionAgent(SuggestionConfig config)
    : config_(std::move(config)) {}

void SuggestionAgent::generateAsync(std::string const& sessionId,
                                    std::string const& query,
                                    std::string const& context) {
    std::thread([this, sessionId, query, context]() {
        try {
            auto& sm = SessionManager::instance();

            std::string sysPrompt = config_.prompts.get(PromptName::SuggestionSystem);
            auto pos = sysPrompt.find("{{context}}");
            if (pos != std::string::npos)
                sysPrompt.replace(pos, 10, context + "\n\nOriginal question: " + query);

            std::vector<ChatMessage> messages;
            messages.push_back({MessageRole::Assistant, sysPrompt});

            ChatOptions opts;
            opts.model = config_.chatModel;
            opts.messages = std::move(messages);
            opts.maxTokens = 256;

            auto& model = ModelRegistry::instance().resolve(opts.model);

            std::string blockId = genId("suggestions");
            model.chatStream(opts, [&](std::string const& delta, bool done) {
                if (done) {
                    // Try to parse the accumulated content as JSON array.
                    auto* session = sm.get(sessionId);
                    if (session) {
                        for (auto const& b : session->blocks) {
                            if (b.id == blockId) {
                                try {
                                    auto arr = json::parse(b.content);
                                    Block parsed;
                                    parsed.id = blockId;
                                    parsed.type = BlockType::Answer;
                                    parsed.meta = arr;
                                    parsed.complete = true;
                                    sm.pushBlock(sessionId, parsed);
                                } catch (...) {
                                    // Not valid JSON — emit as plain text.
                                    sm.updateBlock(sessionId, blockId, "");
                                }
                                break;
                            }
                        }
                    }
                    sm.complete(sessionId);
                } else if (!delta.empty()) {
                    sm.updateBlock(sessionId, blockId, delta);
                }
            });
        } catch (std::exception const& e) {
            perplexica::error(std::format("[suggestion_agent] {}", e.what()));
            SessionManager::instance().error(sessionId, e.what());
        }
    }).detach();
}

} // namespace perplexica
