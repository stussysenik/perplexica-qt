// Base model interface — every provider implements this contract.
// Streaming via callback keeps the HTTP transport layer-agnostic.

#pragma once

#include "perplexica/types.h"

#include <functional>
#include <future>
#include <string>
#include <vector>

namespace perplexica {

struct ChatMessage {
    MessageRole role;
    std::string content;
};

struct ChatOptions {
    ModelRef                 model;
    std::vector<ChatMessage> messages;
    double                   temperature{0.7};
    int                      maxTokens{4096};
    std::vector<std::string> stopSequences;
};

struct ChatResult {
    bool        success{false};
    std::string error;
    std::string text;
};

// One chunk of a streaming response.
using StreamCallback = std::function<void(std::string const& delta, bool done)>;

class BaseModel {
public:
    virtual ~BaseModel() = default;

    [[nodiscard]] virtual Provider provider() const = 0;

    // Non-blocking chat — returns a future for the full result.
    [[nodiscard]] virtual std::future<ChatResult> chatAsync(ChatOptions const& opts);

    // Stream tokens as they arrive. `onDelta` is called on a worker thread.
    virtual void chatStream(ChatOptions const& opts, StreamCallback onDelta);

    // Embedding (optional — not all providers support it).
    [[nodiscard]] virtual std::future<std::vector<float>>
    embedAsync(std::string const& text);

    // Provider-specific API key resolution (from settings or env).
    [[nodiscard]] virtual std::string apiKey(ModelRef const& model) const;

    // Synchronous chat — must be implemented by each provider.
    [[nodiscard]] virtual ChatResult chat(ChatOptions const& opts);
};

} // namespace perplexica
