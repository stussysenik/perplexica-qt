#include <format>
#include "perplexica/agents/session.h"

#include "perplexica/log.h"

namespace perplexica {

SessionManager& SessionManager::instance() {
    static SessionManager m;
    return m;
}

std::string SessionManager::create(std::string const& chatId) {
    std::lock_guard lock(mutex_);
    auto id = "sess_" + std::to_string(
        std::hash<std::string>{}(chatId + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count())));
    sessions_[id] = Session{.id = id, .chatId = chatId};
    perplexica::debug(std::format("[session] created {} for chat {}", id, chatId));
    return id;
}

Session* SessionManager::get(std::string const& sessionId) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(sessionId);
    return it != sessions_.end() ? &it->second : nullptr;
}

int SessionManager::subscribe(std::string const& sessionId, SessionCallback cb) {
    std::lock_guard lock(mutex_);
    int token = nextToken_++;
    subscribers_[sessionId][token] = std::move(cb);
    return token;
}

void SessionManager::unsubscribe(std::string const& sessionId, int token) {
    std::lock_guard lock(mutex_);
    if (auto it = subscribers_.find(sessionId); it != subscribers_.end())
        it->second.erase(token);
}

void SessionManager::pushBlock(std::string const& sessionId, Block block) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(sessionId);
    if (it == sessions_.end()) return;
    it->second.blocks.push_back(block);
    auto subIt = subscribers_.find(sessionId);
    if (subIt == subscribers_.end()) return;
    for (auto& [tok, cb] : subIt->second)
        cb(SessionEvent::Block, block);
}

void SessionManager::updateBlock(std::string const& sessionId,
                                 std::string const& blockId,
                                 std::string const& contentDelta) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(sessionId);
    if (it == sessions_.end()) return;
    Block* target = nullptr;
    for (auto& b : it->second.blocks) {
        if (b.id == blockId) { target = &b; break; }
    }
    if (!target) {
        // Create a streaming answer block on first delta.
        Block b;
        b.id = blockId;
        b.type = BlockType::Answer;
        it->second.blocks.push_back(b);
        target = &it->second.blocks.back();
    }
    target->content += contentDelta;
    auto subIt = subscribers_.find(sessionId);
    if (subIt == subscribers_.end()) return;
    for (auto& [tok, cb] : subIt->second)
        cb(SessionEvent::UpdateBlock, *target);
}

void SessionManager::complete(std::string const& sessionId) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(sessionId);
    if (it != sessions_.end()) it->second.complete = true;
    Block b;
    b.id = "done";
    b.complete = true;
    auto subIt = subscribers_.find(sessionId);
    if (subIt == subscribers_.end()) return;
    for (auto& [tok, cb] : subIt->second)
        cb(SessionEvent::Complete, b);
}

void SessionManager::error(std::string const& sessionId, std::string const& message) {
    std::lock_guard lock(mutex_);
    auto it = sessions_.find(sessionId);
    if (it != sessions_.end()) it->second.error = message;
    Block b;
    b.id = "err";
    b.content = message;
    auto subIt = subscribers_.find(sessionId);
    if (subIt == subscribers_.end()) return;
    for (auto& [tok, cb] : subIt->second)
        cb(SessionEvent::Error, b);
}

void SessionManager::destroy(std::string const& sessionId) {
    std::lock_guard lock(mutex_);
    sessions_.erase(sessionId);
    subscribers_.erase(sessionId);
}

} // namespace perplexica
