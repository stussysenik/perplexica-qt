#include "perplexica/models/providers/openai.h"

#include <nlohmann/json.hpp>

#include <cstdlib>

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string roleToString(MessageRole r) {
    return r == MessageRole::Assistant ? "assistant" : "user";
}

} // namespace

Provider OpenAIModel::provider() const { return Provider::OpenAI; }

std::string OpenAIModel::apiKey(ModelRef const& m) const {
    if (!m.key.empty()) return m.key;
    if (auto* env = std::getenv("OPENAI_API_KEY")) return env;
    return "";
}

std::string OpenAIModel::baseUrl(ModelRef const& m) const {
    if (!m.baseUrl.empty()) return m.baseUrl;
    if (auto* env = std::getenv("OPENAI_BASE_URL")) return env;
    return "https://api.openai.com/v1";
}

ChatResult OpenAIModel::chat(ChatOptions const& opts) {
    auto url = baseUrl(opts.model) + "/chat/completions";
    auto key = apiKey(opts.model);
    if (key.empty()) return {.success = false, .error = "missing OpenAI API key"};

    json body;
    body["model"] = opts.model.key;
    body["stream"] = false;
    body["temperature"] = opts.temperature;
    body["max_tokens"] = opts.maxTokens;
    if (!opts.stopSequences.empty()) body["stop"] = opts.stopSequences;

    json msgs = json::array();
    for (auto const& m : opts.messages) {
        msgs.push_back({{"role", roleToString(m.role)}, {"content", m.content}});
    }
    body["messages"] = msgs;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";
    cfg.headers["Authorization"] = "Bearer " + key;
    cfg.timeoutMs = 120000;

    auto res = http_.post(url, body.dump(), cfg);
    if (!res.ok()) return {.success = false, .error = res.error.empty()
                        ? "HTTP " + std::to_string(res.status) : res.error};

    try {
        auto j = json::parse(res.body);
        return {.success = true,
                .text = j.at("choices").at(0).at("message").at("content").get<std::string>()};
    } catch (std::exception const& e) {
        return {.success = false, .error = e.what()};
    }
}

void OpenAIModel::chatStream(ChatOptions const& opts, StreamCallback onDelta) {
    auto url = baseUrl(opts.model) + "/chat/completions";
    auto key = apiKey(opts.model);
    if (key.empty()) { onDelta("", true); return; }

    json body;
    body["model"] = opts.model.key;
    body["stream"] = true;
    body["temperature"] = opts.temperature;
    body["max_tokens"] = opts.maxTokens;

    json msgs = json::array();
    for (auto const& m : opts.messages) {
        msgs.push_back({{"role", roleToString(m.role)}, {"content", m.content}});
    }
    body["messages"] = msgs;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";
    cfg.headers["Authorization"] = "Bearer " + key;

    http_.postStream(url, body.dump(), [&](std::string const& line) {
        // OpenAI SSE: "data: {...}" lines.
        if (line.find("data:") != 0) return;
        auto data = line.substr(5);
        if (data.find("[DONE]") != std::string::npos) {
            onDelta("", true);
            return;
        }
        try {
            auto j = json::parse(data);
            auto delta = j.at("choices").at(0).at("delta");
            if (delta.contains("content") && !delta.at("content").is_null())
                onDelta(delta.at("content").get<std::string>(), false);
        } catch (...) {}
    }, cfg);
}

} // namespace perplexica
