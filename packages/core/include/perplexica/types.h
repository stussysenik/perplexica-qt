// Core data model — shared across server, agents, and transpiler.
// Mirrors the Perplexica/Vane schema 1:1.

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace perplexica {

// ── Enums ────────────────────────────────────────────────────────────────

enum class Provider {
    Ollama,
    OpenAI,
    Anthropic,
    Gemini,
    Groq,
    Lemonade,
    OpenAICompatible,
};

enum class OptimizationMode { Speed, Balanced, Quality };

enum class SourceKind { Web, Reddit, Academic, Video, Image, News };

enum class MessageRole { Human, Assistant };

enum class BlockType {
    Answer,
    Sources,
    Image,
    Video,
    Weather,
    Stock,
    Calculation,
    News,
    Code,
    Think,
};

NLOHMANN_JSON_SERIALIZE_ENUM(Provider, {
    {Provider::Ollama, "ollama"},
    {Provider::OpenAI, "openai"},
    {Provider::Anthropic, "anthropic"},
    {Provider::Gemini, "gemini"},
    {Provider::Groq, "groq"},
    {Provider::Lemonade, "lemonade"},
    {Provider::OpenAICompatible, "openai-compatible"},
})

NLOHMANN_JSON_SERIALIZE_ENUM(OptimizationMode, {
    {OptimizationMode::Speed, "speed"},
    {OptimizationMode::Balanced, "balanced"},
    {OptimizationMode::Quality, "quality"},
})

NLOHMANN_JSON_SERIALIZE_ENUM(SourceKind, {
    {SourceKind::Web, "web"},
    {SourceKind::Reddit, "reddit"},
    {SourceKind::Academic, "academic"},
    {SourceKind::Video, "video"},
    {SourceKind::Image, "image"},
    {SourceKind::News, "news"},
})

NLOHMANN_JSON_SERIALIZE_ENUM(MessageRole, {
    {MessageRole::Human, "human"},
    {MessageRole::Assistant, "assistant"},
})

NLOHMANN_JSON_SERIALIZE_ENUM(BlockType, {
    {BlockType::Answer, "answer"},
    {BlockType::Sources, "sources"},
    {BlockType::Image, "image"},
    {BlockType::Video, "video"},
    {BlockType::Weather, "weather"},
    {BlockType::Stock, "stock"},
    {BlockType::Calculation, "calculation"},
    {BlockType::News, "news"},
    {BlockType::Code, "code"},
    {BlockType::Think, "think"},
})

// ── Identity ─────────────────────────────────────────────────────────────

struct ModelRef {
    Provider provider;
    std::string key;       // model name or API key depending on provider
    std::string baseUrl;   // optional override endpoint

    bool operator==(ModelRef const&) const = default;
};

void to_json(nlohmann::json& j, ModelRef const& m);
void from_json(nlohmann::json const& j, ModelRef& m);

// ── Messages ─────────────────────────────────────────────────────────────

struct Message {
    std::string messageId;
    std::string chatId;
    MessageRole role;
    std::string content;
    int64_t     createdAt{0};
};

void to_json(nlohmann::json& j, Message const& m);
void from_json(nlohmann::json const& j, Message& m);

// ── Sources ──────────────────────────────────────────────────────────────

struct Source {
    std::string id;
    std::string title;
    std::string url;
    std::string snippet;
    std::string favicon;
    std::vector<std::string> citations;
};

void to_json(nlohmann::json& j, Source const& s);
void from_json(nlohmann::json const& j, Source& s);

// ── Content blocks (streamed response units) ─────────────────────────────

struct Block {
    std::string id;
    BlockType   type{BlockType::Answer};
    std::string content;                 // markdown / text payload
    std::vector<Source> sources;         // for Sources blocks
    nlohmann::json meta;                 // widget-specific payloads
    bool        complete{false};
};

void to_json(nlohmann::json& j, Block const& b);
void from_json(nlohmann::json const& j, Block& b);

// ── Chat ─────────────────────────────────────────────────────────────────

struct Chat {
    std::string id;
    std::string title;
    int64_t     createdAt{0};
    int64_t     updatedAt{0};
    ModelRef    chatModel;
    ModelRef    embeddingModel;
};

void to_json(nlohmann::json& j, Chat const& c);
void from_json(nlohmann::json const& j, Chat& c);

// ── Request / Response ───────────────────────────────────────────────────

struct ChatRequest {
    std::string                 messageId;
    std::string                 chatId;
    std::string                 content;
    OptimizationMode            optimizationMode{OptimizationMode::Balanced};
    std::vector<SourceKind>     sources;
    std::vector<std::pair<MessageRole, std::string>> history;
    std::vector<std::string>    files;
    ModelRef                    chatModel;
    ModelRef                    embeddingModel;
};

void from_json(nlohmann::json const& j, ChatRequest& r);

// ── SSE event envelope ───────────────────────────────────────────────────

enum class EventType { Data, End, Error };

NLOHMANN_JSON_SERIALIZE_ENUM(EventType, {
    {EventType::Data, "data"},
    {EventType::End, "end"},
    {EventType::Error, "error"},
})

struct StreamEvent {
    EventType       type{EventType::Data};
    std::variant<Block, std::string> payload; // Block for data, string for error
    std::string     eventId;
};

// ── Settings ─────────────────────────────────────────────────────────────

struct Settings {
    std::string searxngUrl{"http://localhost:8080"};
    ModelRef    defaultChatModel{Provider::Ollama, "llama3.2"};
    ModelRef    defaultEmbeddingModel{Provider::Ollama, "nomic-embed-text"};
    std::string apiKeyOpenAI;
    std::string apiKeyAnthropic;
    std::string apiKeyGemini;
    std::string apiKeyGroq;
};

void to_json(nlohmann::json& j, Settings const& s);
void from_json(nlohmann::json const& j, Settings& s);

} // namespace perplexica
