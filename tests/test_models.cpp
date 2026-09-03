// Tests for model registry and provider resolution.

#include <catch2/catch_test_macros.hpp>

#include "perplexica/models/base.h"
#include "perplexica/models/registry.h"

using namespace perplexica;

TEST_CASE("ModelRegistry resolves built-in providers", "[models]") {
    registerBuiltInProviders();
    auto& reg = ModelRegistry::instance();

    // Ollama should resolve without an API key.
    ModelRef ollama{Provider::Ollama, "llama3.2"};
    auto& model = reg.resolve(ollama);
    REQUIRE(model.provider() == Provider::Ollama);
}

TEST_CASE("ModelRegistry needsApiKey", "[models]") {
    registerBuiltInProviders();
    auto& reg = ModelRegistry::instance();
    REQUIRE(!reg.needsApiKey(Provider::Ollama));
    REQUIRE(reg.needsApiKey(Provider::OpenAI));
    REQUIRE(reg.needsApiKey(Provider::Anthropic));
    REQUIRE(reg.needsApiKey(Provider::Gemini));
}

TEST_CASE("Provider-to-string consistency", "[models]") {
    // Every provider must have a stable string mapping.
    REQUIRE(nlohmann::json(Provider::Ollama).get<std::string>() == "ollama");
    REQUIRE(nlohmann::json(Provider::OpenAI).get<std::string>() == "openai");
    REQUIRE(nlohmann::json(Provider::Anthropic).get<std::string>() == "anthropic");
    REQUIRE(nlohmann::json(Provider::Gemini).get<std::string>() == "gemini");
    REQUIRE(nlohmann::json(Provider::Groq).get<std::string>() == "groq");
}
