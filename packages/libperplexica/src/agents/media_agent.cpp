#include <format>
#include "perplexica/agents/media_agent.h"
#include "perplexica/models/registry.h"

#include "perplexica/log.h"

namespace perplexica {

namespace {

std::string genId(std::string_view prefix) {
    static thread_local uint64_t counter = 0;
    return std::string(prefix) + "_" + std::to_string(++counter);
}

} // namespace

MediaAgent::MediaAgent(MediaConfig config) : config_(std::move(config)) {}

void MediaAgent::analyzeAsync(std::string const& sessionId,
                              std::string const& question,
                              std::vector<std::string> const& fileIds) {
    std::thread([this, sessionId, question, fileIds]() {
        try {
            auto& sm = SessionManager::instance();

            std::string sysPrompt = config_.prompts.get(PromptName::MediaSystem);
            auto pos = sysPrompt.find("{{mediaContext}}");
            if (pos != std::string::npos)
                sysPrompt.replace(pos, 15,
                    "Files attached: " + std::to_string(fileIds.size()) +
                    ". File IDs: " + [f = &fileIds]() {
                        std::string s;
                        for (auto const& id : *f) s += id + " ";
                        return s;
                    }());
            pos = sysPrompt.find("{{question}}");
            if (pos != std::string::npos)
                sysPrompt.replace(pos, 12, question);

            std::vector<ChatMessage> messages;
            messages.push_back({MessageRole::Assistant, sysPrompt});
            messages.push_back({MessageRole::Human, question});

            ChatOptions opts;
            opts.model = config_.chatModel;
            opts.messages = std::move(messages);

            auto& model = ModelRegistry::instance().resolve(opts.model);

            std::string blockId = genId("media");
            model.chatStream(opts, [&](std::string const& delta, bool done) {
                if (done) sm.complete(sessionId);
                else if (!delta.empty()) sm.updateBlock(sessionId, blockId, delta);
            });
        } catch (std::exception const& e) {
            perplexica::error(std::format("[media_agent] {}", e.what()));
            SessionManager::instance().error(sessionId, e.what());
        }
    }).detach();
}

} // namespace perplexica
