#include "controllers/library_controller.h"

#include <nlohmann/json.hpp>

namespace perplexica {

using json = nlohmann::json;

LibraryController::LibraryController(Database& db) : db_(db) {}

std::string LibraryController::list() const {
    auto chats = db_.listChats();
    return json(chats).dump();
}

std::string LibraryController::get(std::string const& chatId) const {
    auto chat = db_.getChat(chatId);
    if (!chat) return json({{"error", "not found"}}).dump();

    auto messages = db_.getMessages(chatId);
    auto sources = db_.getSources(chatId);

    return json({
        {"chat", *chat},
        {"messages", messages},
        {"sources", sources},
    }).dump();
}

} // namespace perplexica
