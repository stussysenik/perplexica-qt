#include "perplexica/models/providers/ollama.h"

#include <nlohmann/json.hpp>

#include "perplexica/log.h"

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string roleToString(MessageRole r) {
    return r == MessageRole::Assistant ? "assistant" : "user";
}

} // namespace

Provider OllamaModel::provider() const { return Provider::Ollama; }

std::string OllamaModel::baseUrl(ModelRef const& m) const {
    if (!m.baseUrl.empty()) return m.baseUrl;
    if (auto* env = std::getenv("OLLAMA_HOST")) return env;
    return "http://localhost:11434";
}

ChatResult OllamaModel::chat(ChatOptions const& opts) {
    auto url = baseUrl(opts.model) + "/api/chat";

    json body;
    body["model"] = opts.model.key;
    body["stream"] = false;
    body["options"]["temperature"] = opts.temperature;
    body["options"]["num_predict"] = opts.maxTokens;
    if (!opts.stopSequences.empty()) body["options"]["stop"] = opts.stopSequences;

    json msgs = json::array();
    for (auto const& m : opts.messages) {
        msgs.push_back({{"role", roleToString(m.role)}, {"content", m.content}});
    }
    body["messages"] = msgs;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";
    cfg.timeoutMs = 120000;

    auto res = http_.post(url, body.dump(), cfg);
    if (!res.ok()) return {.success = false, .error = res.error.empty()
                        ? "HTTP " + std::to_string(res.status) : res.error};

    try {
        auto j = json::parse(res.body);
        return {.success = true, .text = j.at("message").at("content").get<std::string>()};
    } catch (std::exception const& e) {
        return {.success = false, .error = e.what()};
    }
}

void OllamaModel::chatStream(ChatOptions const& opts, StreamCallback onDelta) {
    auto url = baseUrl(opts.model) + "/api/chat";

    json body;
    body["model"] = opts.model.key;
    body["stream"] = true;
    body["options"]["temperature"] = opts.temperature;
    body["options"]["num_predict"] = opts.maxTokens;

    json msgs = json::array();
    for (auto const& m : opts.messages) {
        msgs.push_back({{"role", roleToString(m.role)}, {"content", m.content}});
    }
    body["messages"] = msgs;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";

    http_.postStream(url, body.dump(), [&](std::string const& line) {
        try {
            auto j = json::parse(line);
            if (j.value("done", false)) {
                onDelta("", true);
                return;
            }
            if (j.contains("message"))
                onDelta(j.at("message").at("content").get<std::string>(), false);
        } catch (...) { /* skip malformed lines */ }
    }, cfg);
}

std::future<std::vector<float>>
OllamaModel::embedAsync(std::string const& text) {
    return std::async(std::launch::async, [this, text]() -> std::vector<float> {
        auto url = baseUrl({Provider::Ollama, ""}) + "/api/embeddings";
        json body;
        // Embedding model defaults to nomic-embed-text; override via key if set.
        body["model"] = "nomic-embed-text";
        body["prompt"] = text;

        HttpConfig cfg;
        cfg.headers["Content-Type"] = "application/json";
        auto res = http_.post(url, body.dump(), cfg);
        if (!res.ok()) return {};
        try {
            auto j = json::parse(res.body);
            return j.at("embedding").get<std::vector<float>>();
        } catch (...) { return {}; }
    });
}

} // namespace perplexica
