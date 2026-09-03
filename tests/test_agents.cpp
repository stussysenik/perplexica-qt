// Tests for the agent/session event system.

#include <catch2/catch_test_macros.hpp>

#include "perplexica/agents/session.h"

using namespace perplexica;

TEST_CASE("SessionManager create and get", "[agents]") {
    auto& sm = SessionManager::instance();
    auto id = sm.create("chat_1");

    auto* session = sm.get(id);
    REQUIRE(session != nullptr);
    REQUIRE(session->chatId == "chat_1");
    REQUIRE(!session->complete);
}

TEST_CASE("SessionManager push and update blocks", "[agents]") {
    auto& sm = SessionManager::instance();
    auto id = sm.create("chat_2");

    Block b;
    b.id = "blk_1";
    b.type = BlockType::Answer;
    b.content = "Hello ";
    sm.pushBlock(id, b);
    sm.updateBlock(id, "blk_1", "world");

    auto* session = sm.get(id);
    REQUIRE(session->blocks.size() == 1);
    REQUIRE(session->blocks[0].content == "Hello world");
}

TEST_CASE("SessionManager subscribe delivers events", "[agents]") {
    auto& sm = SessionManager::instance();
    auto id = sm.create("chat_3");

    int eventsReceived = 0;
    sm.subscribe(id, [&](SessionEvent evt, Block const& /*block*/) {
        (void)evt;
        ++eventsReceived;
    });

    Block b;
    b.id = "blk";
    sm.pushBlock(id, b);
    sm.complete(id);

    REQUIRE(eventsReceived == 2); // push + complete
}

TEST_CASE("SessionManager destroy cleans up", "[agents]") {
    auto& sm = SessionManager::instance();
    auto id = sm.create("chat_4");
    sm.destroy(id);
    REQUIRE(sm.get(id) == nullptr);
}
