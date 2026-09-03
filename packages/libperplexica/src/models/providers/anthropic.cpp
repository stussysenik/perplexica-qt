#include "perplexica/models/providers/anthropic.h"

#include <nlohmann/json.hpp>

#include <cstdlib>

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string roleToString(MessageRole r) {
    return r == MessageRole::Assistant ? "assistant" : "user";
}

} // namespace

Provider AnthropicModel::provider() const { return Provider::Anthropic; }

std::string AnthropicModel::apiKey(ModelRef const& m) const {
    if (!m.key.empty()) return m.key;
    if (auto* env = std::getenv("ANTHROPIC_API_KEY")) return env;
    return "";
}

ChatResult AnthropicModel::chat(ChatOptions const& opts) {
    auto const url = "https://api.anthropic.com/v1/messages";
    auto key = apiKey(opts.model);
    if (key.empty()) return {.success = false, .error = "missing Anthropic API key"};

    json body;
    body["model"] = opts.model.key;
    body["max_tokens"] = opts.maxTokens;
    body["temperature"] = opts.temperature;

    json msgs = json::array();
    for (auto const& m : opts.messages) {
        msgs.push_back({{"role", roleToString(m.role)}, {"content", m.content}});
    }
    body["messages"] = msgs;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";
    cfg.headers["x-api-key"] = key;
    cfg.headers["anthropic-version"] = "2023-06-01";
    cfg.headers["anthropic-dangerous-direct-browser-access"] = "true";
    cfg.timeoutMs = 120000;

    auto res = http_.post(url, body.dump(), cfg);
    if (!res.ok()) return {.success = false, .error = res.error.empty()
                        ? "HTTP " + std::to_string(res.status) : res.error};

    try {
        auto j = json::parse(res.body);
        return {.success = true,
                .text = j.at("content").at(0).at("text").get<std::string>()};
    } catch (std::exception const& e) {
        return {.success = false, .error = e.what()};
    }
}

void AnthropicModel::chatStream(ChatOptions const& opts, StreamCallback onDelta) {
    auto const url = "https://api.anthropic.com/v1/messages";
    auto key = apiKey(opts.model);
    if (key.empty()) { onDelta("", true); return; }

    json body;
    body["model"] = opts.model.key;
    body["max_tokens"] = opts.maxTokens;
    body["temperature"] = opts.temperature;
    body["stream"] = true;

    json msgs = json::array();
    for (auto const& m : opts.messages) {
        msgs.push_back({{"role", roleToString(m.role)}, {"content", m.content}});
    }
    body["messages"] = msgs;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";
    cfg.headers["x-api-key"] = key;
    cfg.headers["anthropic-version"] = "2023-06-01";

    http_.postStream(url, body.dump(), [&](std::string const& line) {
        if (line.find("event:") == 0) return; // skip event: lines, parse data:
        // Anthropic sends SSE with event: and data: lines; we only get data here
        // because the http layer splits on \n. Handle the raw JSON blobs.
        // Actual format: "data: {...}\n"
        try {
            auto j = json::parse(line);
            auto const& type = j.at("type").get<std::string>();
            if (type == "content_block_delta") {
                onDelta(j.at("delta").at("text").get<std::string>(), false);
            } else if (type == "message_stop") {
                onDelta("", true);
            }
        } catch (...) {}
    }, cfg);
}

} // namespace perplexica
