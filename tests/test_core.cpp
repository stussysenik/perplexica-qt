// Tests for core types — serialization round-trips and enum mapping.

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "perplexica/types.h"

using namespace perplexica;
using json = nlohmann::json;

TEST_CASE("Provider enum serializes to string", "[core]") {
    json j = Provider::Ollama;
    REQUIRE(j == "ollama");
    auto back = j.get<Provider>();
    REQUIRE(back == Provider::Ollama);
}

TEST_CASE("OptimizationMode round-trips", "[core]") {
    json j = OptimizationMode::Quality;
    REQUIRE(j == "quality");
    REQUIRE(j.get<OptimizationMode>() == OptimizationMode::Quality);
}

TEST_CASE("ModelRef serialization", "[core]") {
    ModelRef m{Provider::OpenAI, "gpt-4", "https://api.openai.com/v1"};
    json j = m;
    auto back = j.get<ModelRef>();
    REQUIRE(back.provider == Provider::OpenAI);
    REQUIRE(back.key == "gpt-4");
    REQUIRE(back.baseUrl == "https://api.openai.com/v1");
}

TEST_CASE("ChatRequest deserialization", "[core]") {
    // history is an array of [role, content] pairs — build explicitly so
    // nlohmann doesn't collapse the inner braces into an object.
    json history = json::array();
    history.push_back(json::array({"human", "Hi"}));
    history.push_back(json::array({"assistant", "Hello!"}));
    json j = {
        {"messageId", "msg_1"},
        {"chatId", "chat_1"},
        {"content", "Hello"},
        {"optimizationMode", "balanced"},
        {"sources", {"web", "news"}},
        {"history", history},
    };
    auto req = j.get<ChatRequest>();
    REQUIRE(req.messageId == "msg_1");
    REQUIRE(req.content == "Hello");
    REQUIRE(req.optimizationMode == OptimizationMode::Balanced);
    REQUIRE(req.sources.size() == 2);
    REQUIRE(req.history.size() == 2);
}

TEST_CASE("Block serialization with sources", "[core]") {
    Block b;
    b.id = "b1";
    b.type = BlockType::Sources;
    b.content = "";
    b.sources.push_back({"s1", "Title", "https://example.com", "snippet", "", {}});
    b.complete = true;

    json j = b;
    auto back = j.get<Block>();
    REQUIRE(back.id == "b1");
    REQUIRE(back.type == BlockType::Sources);
    REQUIRE(back.sources.size() == 1);
    REQUIRE(back.sources[0].title == "Title");
}

TEST_CASE("Settings round-trip", "[core]") {
    Settings s;
    s.searxngUrl = "http://localhost:8080";
    s.defaultChatModel = {Provider::Ollama, "llama3"};
    s.apiKeyOpenAI = "sk-test";

    json j = s;
    auto back = j.get<Settings>();
    REQUIRE(back.searxngUrl == "http://localhost:8080");
    REQUIRE(back.defaultChatModel.key == "llama3");
    REQUIRE(back.apiKeyOpenAI == "sk-test");
}
