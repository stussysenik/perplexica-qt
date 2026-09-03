// Tests for the SQLite database layer.

#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "perplexica/db/database.h"
#include "perplexica/types.h"

using namespace perplexica;

namespace {

Database& testDb() {
    static Database db(":memory:");
    return db;
}

// Some tests reference chat_test_1 as a foreign-key parent. Create it on demand
// so each test is independent of execution order.
void ensureTestChat() {
    auto& db = testDb();
    if (db.getChat("chat_test_1").has_value()) return;
    Chat c;
    c.id = "chat_test_1";
    c.title = "Test Chat";
    c.createdAt = 1000;
    c.updatedAt = 2000;
    c.chatModel = {Provider::Ollama, "llama3"};
    c.embeddingModel = {Provider::Ollama, "nomic-embed-text"};
    db.createChat(c);
}

} // namespace

TEST_CASE("Database creates and lists chats", "[db]") {
    auto& db = testDb();

    Chat c;
    c.id = "chat_test_1";
    c.title = "Test Chat";
    c.createdAt = 1000;
    c.updatedAt = 2000;
    c.chatModel = {Provider::Ollama, "llama3"};
    c.embeddingModel = {Provider::Ollama, "nomic-embed-text"};
    db.createChat(c);

    auto chats = db.listChats();
    REQUIRE(chats.size() == 1);
    REQUIRE(chats[0].id == "chat_test_1");
    REQUIRE(chats[0].title == "Test Chat");
}

TEST_CASE("Database messages CRUD", "[db]") {
    auto& db = testDb();
    ensureTestChat();

    Message m;
    m.messageId = "msg_1";
    m.chatId = "chat_test_1";
    m.role = MessageRole::Human;
    m.content = "Hello world";
    m.createdAt = 3000;
    db.insertMessage(m);

    auto msgs = db.getMessages("chat_test_1");
    REQUIRE(msgs.size() == 1);
    REQUIRE(msgs[0].content == "Hello world");
    REQUIRE(msgs[0].role == MessageRole::Human);
}

TEST_CASE("Database sources CRUD", "[db]") {
    auto& db = testDb();
    ensureTestChat();

    std::vector<Source> sources = {
        {"s1", "Example", "https://example.com", "snippet text", "", {}},
        {"s2", "Other", "https://other.com", "more text", "", {}},
    };
    db.insertSources("chat_test_1", sources);

    auto got = db.getSources("chat_test_1");
    REQUIRE(got.size() == 2);
    REQUIRE(got[0].title == "Example");
}

TEST_CASE("Database settings persistence", "[db]") {
    auto& db = testDb();

    Settings s;
    s.searxngUrl = "http://test:8080";
    s.apiKeyOpenAI = "sk-12345";
    db.saveSettings(s);

    auto loaded = db.loadSettings();
    REQUIRE(loaded.searxngUrl == "http://test:8080");
    REQUIRE(loaded.apiKeyOpenAI == "sk-12345");
}
