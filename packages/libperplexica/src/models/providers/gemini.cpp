#include "perplexica/models/providers/gemini.h"

#include <nlohmann/json.hpp>

#include <cstdlib>

namespace perplexica {

using json = nlohmann::json;

namespace {

std::string roleToString(MessageRole r) {
    return r == MessageRole::Assistant ? "model" : "user";
}

} // namespace

Provider GeminiModel::provider() const { return Provider::Gemini; }

std::string GeminiModel::apiKey(ModelRef const& m) const {
    if (!m.key.empty()) return m.key;
    if (auto* env = std::getenv("GEMINI_API_KEY")) return env;
    if (auto* env = std::getenv("GOOGLE_API_KEY")) return env;
    return "";
}

ChatResult GeminiModel::chat(ChatOptions const& opts) {
    auto key = apiKey(opts.model);
    if (key.empty()) return {.success = false, .error = "missing Gemini API key"};

    auto const url = "https://generativelanguage.googleapis.com/v1beta/models/"
                     + opts.model.key + ":generateContent?key=" + key;

    json contents = json::array();
    for (auto const& m : opts.messages) {
        contents.push_back({
            {"role", roleToString(m.role)},
            {"parts", {{{"text", m.content}}}}
        });
    }

    json body;
    body["contents"] = contents;
    body["generationConfig"]["temperature"] = opts.temperature;
    body["generationConfig"]["maxOutputTokens"] = opts.maxTokens;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";
    cfg.timeoutMs = 120000;

    auto res = http_.post(url, body.dump(), cfg);
    if (!res.ok()) return {.success = false, .error = res.error.empty()
                        ? "HTTP " + std::to_string(res.status) : res.error};

    try {
        auto j = json::parse(res.body);
        return {.success = true,
                .text = j.at("candidates").at(0).at("content").at("parts")
                         .at(0).at("text").get<std::string>()};
    } catch (std::exception const& e) {
        return {.success = false, .error = e.what()};
    }
}

void GeminiModel::chatStream(ChatOptions const& opts, StreamCallback onDelta) {
    auto key = apiKey(opts.model);
    if (key.empty()) { onDelta("", true); return; }

    auto const url = "https://generativelanguage.googleapis.com/v1beta/models/"
                     + opts.model.key + ":streamGenerateContent?alt=sse&key=" + key;

    json contents = json::array();
    for (auto const& m : opts.messages) {
        contents.push_back({
            {"role", roleToString(m.role)},
            {"parts", {{{"text", m.content}}}}
        });
    }

    json body;
    body["contents"] = contents;
    body["generationConfig"]["temperature"] = opts.temperature;
    body["generationConfig"]["maxOutputTokens"] = opts.maxTokens;

    HttpConfig cfg;
    cfg.headers["Content-Type"] = "application/json";

    http_.postStream(url, body.dump(), [&](std::string const& line) {
        if (line.find("data:") != 0) return;
        try {
            auto j = json::parse(line.substr(5));
            auto text = j.at("candidates").at(0).at("content").at("parts")
                          .at(0).at("text").get<std::string>();
            onDelta(text, false);
            if (j.at("candidates").at(0).value("finishReason", "") == "STOP")
                onDelta("", true);
        } catch (...) {}
    }, cfg);
}

} // namespace perplexica
