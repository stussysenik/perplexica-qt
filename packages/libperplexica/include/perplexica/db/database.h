// SQLite database layer — mirrors the Drizzle schema 1:1.
// Tables: chats, messages, sources, settings, files, chat_files.
// Repository pattern: each table gets a focused DAO.

#pragma once

#include "perplexica/types.h"

#include <sqlite3.h>

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace perplexica {

class Database {
public:
    explicit Database(std::string path = "perplexica.db");
    ~Database();

    // Non-copyable, non-movable (holds sqlite handle).
    Database(Database const&) = delete;
    Database& operator=(Database const&) = delete;

    // ── Chats ────────────────────────────────────────────────────────
    void createChat(Chat const& chat);
    void updateChatTimestamp(std::string const& chatId);
    void deleteChat(std::string const& chatId);
    [[nodiscard]] std::optional<Chat> getChat(std::string const& chatId);
    [[nodiscard]] std::vector<Chat> listChats();

    // ── Messages ─────────────────────────────────────────────────────
    void insertMessage(Message const& msg);
    [[nodiscard]] std::vector<Message> getMessages(std::string const& chatId);

    // ── Sources ──────────────────────────────────────────────────────
    void insertSources(std::string const& chatId, std::vector<Source> const& sources);
    [[nodiscard]] std::vector<Source> getSources(std::string const& chatId);

    // ── Settings ─────────────────────────────────────────────────────
    void saveSettings(Settings const& s);
    [[nodiscard]] Settings loadSettings();

    // ── Files (uploads) ──────────────────────────────────────────────
    void insertFile(std::string const& id, std::string const& name,
                    std::string const& type, std::string const& path);
    void linkFileToChat(std::string const& chatId, std::string const& fileId);
    [[nodiscard]] std::vector<std::string> getFiles(std::string const& chatId);

    // ── Raw access ───────────────────────────────────────────────────
    [[nodiscard]] sqlite3* handle() { return db_; }

private:
    void exec(std::string const& sql);
    void migrate();

    sqlite3* db_{nullptr};
    std::mutex mutex_;
};

} // namespace perplexica
