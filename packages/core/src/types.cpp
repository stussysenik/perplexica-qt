#include "perplexica/types.h"

namespace perplexica {

// ── ModelRef ─────────────────────────────────────────────────────────────

void to_json(nlohmann::json& j, ModelRef const& m) {
    j = nlohmann::json{{"provider", m.provider}, {"key", m.key}};
    if (!m.baseUrl.empty()) j["baseUrl"] = m.baseUrl;
}

void from_json(nlohmann::json const& j, ModelRef& m) {
    j.at("provider").get_to(m.provider);
    j.at("key").get_to(m.key);
    if (j.contains("baseUrl")) j.at("baseUrl").get_to(m.baseUrl);
}

// ── Message ──────────────────────────────────────────────────────────────

void to_json(nlohmann::json& j, Message const& m) {
    j = nlohmann::json{
        {"messageId", m.messageId},
        {"chatId", m.chatId},
        {"role", m.role},
        {"content", m.content},
        {"createdAt", m.createdAt},
    };
}

void from_json(nlohmann::json const& j, Message& m) {
    j.at("messageId").get_to(m.messageId);
    j.at("chatId").get_to(m.chatId);
    j.at("role").get_to(m.role);
    j.at("content").get_to(m.content);
    if (j.contains("createdAt")) j.at("createdAt").get_to(m.createdAt);
}

// ── Source ───────────────────────────────────────────────────────────────

void to_json(nlohmann::json& j, Source const& s) {
    j = nlohmann::json{
        {"id", s.id},
        {"title", s.title},
        {"url", s.url},
        {"snippet", s.snippet},
        {"favicon", s.favicon},
        {"citations", s.citations},
    };
}

void from_json(nlohmann::json const& j, Source& s) {
    j.at("id").get_to(s.id);
    j.at("title").get_to(s.title);
    j.at("url").get_to(s.url);
    if (j.contains("snippet")) j.at("snippet").get_to(s.snippet);
    if (j.contains("favicon")) j.at("favicon").get_to(s.favicon);
    if (j.contains("citations")) j.at("citations").get_to(s.citations);
}

// ── Block ────────────────────────────────────────────────────────────────

void to_json(nlohmann::json& j, Block const& b) {
    j = nlohmann::json{
        {"id", b.id},
        {"type", b.type},
        {"content", b.content},
        {"sources", b.sources},
        {"meta", b.meta},
        {"complete", b.complete},
    };
}

void from_json(nlohmann::json const& j, Block& b) {
    j.at("id").get_to(b.id);
    j.at("type").get_to(b.type);
    j.at("content").get_to(b.content);
    if (j.contains("sources")) j.at("sources").get_to(b.sources);
    if (j.contains("meta")) j.at("meta").get_to(b.meta);
    if (j.contains("complete")) j.at("complete").get_to(b.complete);
}

// ── Chat ─────────────────────────────────────────────────────────────────

void to_json(nlohmann::json& j, Chat const& c) {
    j = nlohmann::json{
        {"id", c.id},
        {"title", c.title},
        {"createdAt", c.createdAt},
        {"updatedAt", c.updatedAt},
        {"chatModel", c.chatModel},
        {"embeddingModel", c.embeddingModel},
    };
}

void from_json(nlohmann::json const& j, Chat& c) {
    j.at("id").get_to(c.id);
    j.at("title").get_to(c.title);
    if (j.contains("createdAt")) j.at("createdAt").get_to(c.createdAt);
    if (j.contains("updatedAt")) j.at("updatedAt").get_to(c.updatedAt);
    if (j.contains("chatModel")) j.at("chatModel").get_to(c.chatModel);
    if (j.contains("embeddingModel")) j.at("embeddingModel").get_to(c.embeddingModel);
}

// ── ChatRequest ──────────────────────────────────────────────────────────

void from_json(nlohmann::json const& j, ChatRequest& r) {
    j.at("messageId").get_to(r.messageId);
    j.at("chatId").get_to(r.chatId);
    j.at("content").get_to(r.content);
    if (j.contains("optimizationMode"))
        j.at("optimizationMode").get_to(r.optimizationMode);
    if (j.contains("sources"))
        j.at("sources").get_to(r.sources);
    if (j.contains("history")) {
        for (auto const& h : j.at("history")) {
            auto role = h.at(0).get<MessageRole>();
            auto text = h.at(1).get<std::string>();
            r.history.emplace_back(role, text);
        }
    }
    if (j.contains("files")) j.at("files").get_to(r.files);
    if (j.contains("chatModel")) j.at("chatModel").get_to(r.chatModel);
    if (j.contains("embeddingModel"))
        j.at("embeddingModel").get_to(r.embeddingModel);
}

// ── Settings ─────────────────────────────────────────────────────────────

void to_json(nlohmann::json& j, Settings const& s) {
    j = nlohmann::json{
        {"searxngUrl", s.searxngUrl},
        {"defaultChatModel", s.defaultChatModel},
        {"defaultEmbeddingModel", s.defaultEmbeddingModel},
        {"apiKeyOpenAI", s.apiKeyOpenAI},
        {"apiKeyAnthropic", s.apiKeyAnthropic},
        {"apiKeyGemini", s.apiKeyGemini},
        {"apiKeyGroq", s.apiKeyGroq},
    };
}

void from_json(nlohmann::json const& j, Settings& s) {
    if (j.contains("searxngUrl")) j.at("searxngUrl").get_to(s.searxngUrl);
    if (j.contains("defaultChatModel"))
        j.at("defaultChatModel").get_to(s.defaultChatModel);
    if (j.contains("defaultEmbeddingModel"))
        j.at("defaultEmbeddingModel").get_to(s.defaultEmbeddingModel);
    if (j.contains("apiKeyOpenAI")) j.at("apiKeyOpenAI").get_to(s.apiKeyOpenAI);
    if (j.contains("apiKeyAnthropic")) j.at("apiKeyAnthropic").get_to(s.apiKeyAnthropic);
    if (j.contains("apiKeyGemini")) j.at("apiKeyGemini").get_to(s.apiKeyGemini);
    if (j.contains("apiKeyGroq")) j.at("apiKeyGroq").get_to(s.apiKeyGroq);
}

} // namespace perplexica
