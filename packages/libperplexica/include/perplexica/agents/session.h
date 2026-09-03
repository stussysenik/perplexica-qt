// Session — the event bus that decouples agents from the HTTP layer.
// Agents push blocks; subscribers (the SSE route) forward them to clients.
// Mirrors the original's session/event architecture 1:1.

#pragma once

#include "perplexica/types.h"

#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace perplexica {

enum class SessionEvent { Block, UpdateBlock, Complete, Error };

using SessionCallback = std::function<void(SessionEvent, Block const& block)>;

struct Session {
    std::string id;
    std::string chatId;
    std::vector<Block> blocks;
    bool complete{false};
    std::string error;
};

class SessionManager {
public:
    static SessionManager& instance();

    // Create a session, return its id.
    [[nodiscard]] std::string create(std::string const& chatId);

    [[nodiscard]] Session* get(std::string const& sessionId);

    // Subscribe to events for a session. Returns an unsubscribe token.
    int subscribe(std::string const& sessionId, SessionCallback cb);
    void unsubscribe(std::string const& sessionId, int token);

    // Agent-facing: push a completed block.
    void pushBlock(std::string const& sessionId, Block block);
    // Agent-facing: update an existing block's content (streaming).
    void updateBlock(std::string const& sessionId, std::string const& blockId,
                     std::string const& contentDelta);
    void complete(std::string const& sessionId);
    void error(std::string const& sessionId, std::string const& message);

    void destroy(std::string const& sessionId);

private:
    SessionManager() = default;
    std::mutex mutex_;
    int nextToken_{1};
    std::unordered_map<std::string, Session> sessions_;
    std::unordered_map<std::string, std::unordered_map<int, SessionCallback>> subscribers_;
};

} // namespace perplexica
