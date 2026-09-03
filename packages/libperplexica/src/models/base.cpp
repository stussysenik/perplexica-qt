#include "perplexica/models/base.h"

#include <thread>

#include "perplexica/log.h"

namespace perplexica {

std::future<ChatResult> BaseModel::chatAsync(ChatOptions const& opts) {
    return std::async(std::launch::async, [this, opts] { return chat(opts); });
}

void BaseModel::chatStream(ChatOptions const& opts, StreamCallback onDelta) {
    // Default: fall back to non-streaming and emit one chunk.
    auto res = chat(opts);
    if (res.success) {
        onDelta(res.text, true);
    } else {
        onDelta("", true);
    }
}

std::future<std::vector<float>>
BaseModel::embedAsync(std::string const& /*text*/) {
    return std::async(std::launch::async, []() -> std::vector<float> {
        perplexica::warn("[model] embedding not implemented for this provider");
        return {};
    });
}

std::string BaseModel::apiKey(ModelRef const& /*model*/) const { return ""; }

ChatResult BaseModel::chat(ChatOptions const& /*opts*/) {
    return {.success = false, .error = "not implemented"};
}

} // namespace perplexica
