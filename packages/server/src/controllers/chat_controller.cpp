#include <format>
#include "controllers/chat_controller.h"
#include "perplexica/agents/session.h"
#include "perplexica/models/registry.h"

#include <nlohmann/json.hpp>

#include <chrono>

#include "perplexica/log.h"

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string genId(std::string_view prefix) {
    auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    return std::string(prefix) + "_" + std::to_string(now);
}

// Validate incoming chat request. Throws on invalid input.
ChatRequest validateChat(json const& j) {
    ChatRequest r;

    if (!j.contains("messageId") || !j.contains("chatId") ||
        !j.contains("content"))
        throw std::invalid_argument("missing required fields: messageId, "
                                    "chatId, content");

    r.messageId = j.at("messageId").get<std::string>();
    r.chatId = j.at("chatId").get<std::string>();
    r.content = j.at("content").get<std::string>();

    if (r.content.empty())
        throw std::invalid_argument("message content cannot be empty");

    if (j.contains("optimizationMode"))
        r.optimizationMode = j.at("optimizationMode").get<OptimizationMode>();
    if (j.contains("sources"))
        r.sources = j.at("sources").get<std::vector<SourceKind>>();
    if (j.contains("files"))
        r.files = j.at("files").get<std::vector<std::string>>();
    if (j.contains("history")) {
        for (auto const& h : j.at("history")) {
            r.history.push_back({h.at(0).get<MessageRole>(),
                                 h.at(1).get<std::string>()});
        }
    }

    // Resolve models: use request overrides or fall back to settings defaults.
    if (j.contains("chatModel"))
        r.chatModel = j.at("chatModel").get<ModelRef>();
    else
        r.chatModel = {.provider = Provider::Ollama, .key = "llama3.2"};

    if (j.contains("embeddingModel"))
        r.embeddingModel = j.at("embeddingModel").get<ModelRef>();
    else
        r.embeddingModel = {.provider = Provider::Ollama,
                            .key = "nomic-embed-text"};

    return r;
}

} // namespace

ChatController::ChatController(ChatControllerConfig config)
    : config_(std::move(config)) {}

void ChatController::handle(
    std::string const& body,
    std::function<void(std::string const&)> const& onEvent) {

    // Parse + validate.
    ChatRequest req;
    try {
        auto j = json::parse(body);
        req = validateChat(j);
    } catch (std::exception const& e) {
        json err = {{"error", e.what()}};
        onEvent("data: " + err.dump() + "\n\n");
        onEvent("data: [DONE]\n\n");
        return;
    }

    // Ensure chat exists in DB.
    try {
        auto existing = config_.db.getChat(req.chatId);
        if (!existing) {
            Chat c;
            c.id = req.chatId;
            c.title = req.content.substr(0, 60);
            c.createdAt = c.updatedAt = std::chrono::duration_cast<
                std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            c.chatModel = req.chatModel;
            c.embeddingModel = req.embeddingModel;
            config_.db.createChat(c);
        } else {
            config_.db.updateChatTimestamp(req.chatId);
        }
    } catch (std::exception const& e) {
        perplexica::warn(std::format("[chat] db error (non-fatal): {}", e.what()));
    }

    // Persist user message.
    try {
        Message userMsg;
        userMsg.messageId = req.messageId;
        userMsg.chatId = req.chatId;
        userMsg.role = MessageRole::Human;
        userMsg.content = req.content;
        userMsg.createdAt = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        config_.db.insertMessage(userMsg);
    } catch (std::exception const& e) {
        perplexica::warn(std::format("[chat] message persist error: {}", e.what()));
    }

    // Create session and subscribe.
    auto& sm = SessionManager::instance();
    auto sessionId = sm.create(req.chatId);

    // Load history from DB for richer context.
    std::vector<Message> history;
    try {
        history = config_.db.getMessages(req.chatId);
    } catch (...) {}

    // Build search config.
    SearchConfig sc;
    sc.chatModel = req.chatModel;
    sc.embeddingModel = req.embeddingModel;
    sc.mode = req.optimizationMode;
    sc.sources = req.sources;
    sc.searxngUrl = config_.settings.searxngUrl;
    sc.prompts = config_.prompts;

    SearchAgent agent(sc);

    // Subscribe to session events and forward as SSE.
    int token = sm.subscribe(sessionId, [&](SessionEvent evt, Block const& block) {
        json payload;
        switch (evt) {
            case SessionEvent::Block:
                payload = {{"type", "block"}, {"block", block}};
                break;
            case SessionEvent::UpdateBlock:
                payload = {{"type", "updateBlock"}, {"block", block}};
                break;
            case SessionEvent::Complete:
                payload = {{"type", "researchComplete"}};
                break;
            case SessionEvent::Error:
                payload = {{"type", "error"}, {"message", block.content}};
                break;
        }
        onEvent("data: " + payload.dump() + "\n\n");
        if (evt == SessionEvent::Complete || evt == SessionEvent::Error) {
            onEvent("data: [DONE]\n\n");
            sm.unsubscribe(sessionId, token);
        }
    });

    // Kick off the search (non-blocking).
    agent.searchAsync(sessionId, req.content, history);
}

} // namespace perplexica
