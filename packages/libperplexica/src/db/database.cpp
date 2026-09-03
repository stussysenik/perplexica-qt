#include "perplexica/db/database.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdio>

#include "perplexica/log.h"

namespace perplexica {

using json = nlohmann::json;

namespace {

int64_t now() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

// ── Lightweight statement helper ────────────────────────────────────────

class Stmt {
public:
    Stmt(sqlite3* db, std::string const& sql) {
        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt_, nullptr) != SQLITE_OK)
            throw std::runtime_error(std::string("prepare failed: ") +
                                     sqlite3_errmsg(db));
    }
    ~Stmt() { if (stmt_) sqlite3_finalize(stmt_); }
    Stmt(Stmt const&) = delete;
    Stmt& operator=(Stmt const&) = delete;
    [[nodiscard]] sqlite3_stmt* get() const { return stmt_; }

private:
    sqlite3_stmt* stmt_{nullptr};
};

// NOTE: named bindp (not bind) to avoid collision with std::bind from
// <functional>, which is included transitively and would otherwise be
// selected by ADL for std::string arguments.
static void bindp(sqlite3_stmt* s, int idx, std::string const& v) {
    sqlite3_bind_text(s, idx, v.c_str(), -1, SQLITE_TRANSIENT);
}
static void bindp(sqlite3_stmt* s, int idx, int64_t v) {
    sqlite3_bind_int64(s, idx, v);
}
static void bindp(sqlite3_stmt* s, int idx, int v) {
    sqlite3_bind_int(s, idx, v);
}

std::string columnStr(sqlite3_stmt* s, int col) {
    auto* t = sqlite3_column_text(s, col);
    return t ? reinterpret_cast<const char*>(t) : "";
}
int64_t columnInt(sqlite3_stmt* s, int col) { return sqlite3_column_int64(s, col); }

} // namespace

// ── Database ────────────────────────────────────────────────────────────

Database::Database(std::string path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK)
        throw std::runtime_error("cannot open database: " + path);
    sqlite3_exec(db_, "PRAGMA journal_mode=WAL; PRAGMA foreign_keys=ON;", nullptr, nullptr, nullptr);
    migrate();
}

Database::~Database() {
    if (db_) sqlite3_close(db_);
}

void Database::exec(std::string const& sql) {
    std::lock_guard lock(mutex_);
    char* err = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "unknown";
        sqlite3_free(err);
        throw std::runtime_error("SQL error: " + msg);
    }
}

void Database::migrate() {
    exec(R"(
        CREATE TABLE IF NOT EXISTS chats (
            id TEXT PRIMARY KEY,
            title TEXT NOT NULL,
            created_at INTEGER NOT NULL,
            updated_at INTEGER NOT NULL,
            chat_model TEXT NOT NULL,
            embedding_model TEXT NOT NULL
        );
    )");
    exec(R"(
        CREATE TABLE IF NOT EXISTS messages (
            message_id TEXT PRIMARY KEY,
            chat_id TEXT NOT NULL REFERENCES chats(id) ON DELETE CASCADE,
            role TEXT NOT NULL,
            content TEXT NOT NULL,
            created_at INTEGER NOT NULL
        );
    )");
    exec(R"(
        CREATE TABLE IF NOT EXISTS sources (
            id TEXT NOT NULL,
            chat_id TEXT NOT NULL REFERENCES chats(id) ON DELETE CASCADE,
            title TEXT NOT NULL,
            url TEXT NOT NULL,
            snippet TEXT,
            favicon TEXT,
            PRIMARY KEY (id, chat_id)
        );
    )");
    exec(R"(
        CREATE TABLE IF NOT EXISTS settings (
            key TEXT PRIMARY KEY,
            value TEXT NOT NULL
        );
    )");
    exec(R"(
        CREATE TABLE IF NOT EXISTS files (
            id TEXT PRIMARY KEY,
            name TEXT NOT NULL,
            type TEXT NOT NULL,
            path TEXT NOT NULL
        );
    )");
    exec(R"(
        CREATE TABLE IF NOT EXISTS chat_files (
            chat_id TEXT NOT NULL REFERENCES chats(id) ON DELETE CASCADE,
            file_id TEXT NOT NULL REFERENCES files(id) ON DELETE CASCADE,
            PRIMARY KEY (chat_id, file_id)
        );
    )");
    perplexica::info("[db] schema migrated");
}

// ── Chats ───────────────────────────────────────────────────────────────

void Database::createChat(Chat const& chat) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "INSERT INTO chats (id,title,created_at,updated_at,chat_model,embedding_model)"
                " VALUES (?,?,?,?,?,?)");
    auto cm = json(chat.chatModel).dump();
    auto em = json(chat.embeddingModel).dump();
    bindp(s.get(), 1, chat.id);
    bindp(s.get(), 2, chat.title);
    bindp(s.get(), 3, chat.createdAt ? chat.createdAt : now());
    bindp(s.get(), 4, chat.updatedAt ? chat.updatedAt : now());
    bindp(s.get(), 5, cm);
    bindp(s.get(), 6, em);
    if (sqlite3_step(s.get()) != SQLITE_DONE)
        perplexica::error(std::format("[db] createChat step failed: {}", sqlite3_errmsg(db_)));
}

void Database::updateChatTimestamp(std::string const& chatId) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "UPDATE chats SET updated_at=? WHERE id=?");
    bindp(s.get(), 1, now());
    bindp(s.get(), 2, chatId);
    sqlite3_step(s.get());
}

void Database::deleteChat(std::string const& chatId) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "DELETE FROM chats WHERE id=?");
    bindp(s.get(), 1, chatId);
    sqlite3_step(s.get());
}

std::optional<Chat> Database::getChat(std::string const& chatId) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "SELECT id,title,created_at,updated_at,chat_model,embedding_model "
                "FROM chats WHERE id=?");
    bindp(s.get(), 1, chatId);
    if (sqlite3_step(s.get()) != SQLITE_ROW) return std::nullopt;
    Chat c;
    c.id = columnStr(s.get(), 0);
    c.title = columnStr(s.get(), 1);
    c.createdAt = columnInt(s.get(), 2);
    c.updatedAt = columnInt(s.get(), 3);
    c.chatModel = json::parse(columnStr(s.get(), 4)).get<ModelRef>();
    c.embeddingModel = json::parse(columnStr(s.get(), 5)).get<ModelRef>();
    return c;
}

std::vector<Chat> Database::listChats() {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "SELECT id,title,created_at,updated_at,chat_model,embedding_model "
                "FROM chats ORDER BY updated_at DESC");
    std::vector<Chat> out;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
        Chat c;
        c.id = columnStr(s.get(), 0);
        c.title = columnStr(s.get(), 1);
        c.createdAt = columnInt(s.get(), 2);
        c.updatedAt = columnInt(s.get(), 3);
        c.chatModel = json::parse(columnStr(s.get(), 4)).get<ModelRef>();
        c.embeddingModel = json::parse(columnStr(s.get(), 5)).get<ModelRef>();
        out.push_back(std::move(c));
    }
    return out;
}

// ── Messages ────────────────────────────────────────────────────────────

void Database::insertMessage(Message const& msg) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "INSERT INTO messages (message_id,chat_id,role,content,created_at)"
                " VALUES (?,?,?,?,?)");
    bindp(s.get(), 1, msg.messageId);
    bindp(s.get(), 2, msg.chatId);
    bindp(s.get(), 3, json(msg.role).dump());
    bindp(s.get(), 4, msg.content);
    bindp(s.get(), 5, msg.createdAt ? msg.createdAt : now());
    sqlite3_step(s.get());
}

std::vector<Message> Database::getMessages(std::string const& chatId) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "SELECT message_id,chat_id,role,content,created_at FROM messages "
                "WHERE chat_id=? ORDER BY created_at ASC");
    bindp(s.get(), 1, chatId);
    std::vector<Message> out;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
        Message m;
        m.messageId = columnStr(s.get(), 0);
        m.chatId = columnStr(s.get(), 1);
        m.role = json::parse(columnStr(s.get(), 2)).get<MessageRole>();
        m.content = columnStr(s.get(), 3);
        m.createdAt = columnInt(s.get(), 4);
        out.push_back(std::move(m));
    }
    return out;
}

// ── Sources ─────────────────────────────────────────────────────────────

void Database::insertSources(std::string const& chatId,
                             std::vector<Source> const& sources) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "INSERT INTO sources (id,chat_id,title,url,snippet,favicon)"
                " VALUES (?,?,?,?,?,?)");
    for (auto const& src : sources) {
        sqlite3_reset(s.get());
        bindp(s.get(), 1, src.id);
        bindp(s.get(), 2, chatId);
        bindp(s.get(), 3, src.title);
        bindp(s.get(), 4, src.url);
        bindp(s.get(), 5, src.snippet);
        bindp(s.get(), 6, src.favicon);
        sqlite3_step(s.get());
    }
}

std::vector<Source> Database::getSources(std::string const& chatId) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "SELECT id,title,url,snippet,favicon FROM sources WHERE chat_id=?");
    bindp(s.get(), 1, chatId);
    std::vector<Source> out;
    while (sqlite3_step(s.get()) == SQLITE_ROW) {
        Source src;
        src.id = columnStr(s.get(), 0);
        src.title = columnStr(s.get(), 1);
        src.url = columnStr(s.get(), 2);
        src.snippet = columnStr(s.get(), 3);
        src.favicon = columnStr(s.get(), 4);
        out.push_back(std::move(src));
    }
    return out;
}

// ── Settings ────────────────────────────────────────────────────────────

void Database::saveSettings(Settings const& s) {
    std::lock_guard lock(mutex_);
    Stmt st(db_, "INSERT OR REPLACE INTO settings (key,value) VALUES (?,?)");
    auto j = json(s).dump();

    sqlite3_reset(st.get());
    bindp(st.get(), 1, "searxngUrl");
    bindp(st.get(), 2, s.searxngUrl);
    sqlite3_step(st.get());

    sqlite3_reset(st.get());
    bindp(st.get(), 1, "defaultChatModel");
    bindp(st.get(), 2, json(s.defaultChatModel).dump());
    sqlite3_step(st.get());

    sqlite3_reset(st.get());
    bindp(st.get(), 1, "defaultEmbeddingModel");
    bindp(st.get(), 2, json(s.defaultEmbeddingModel).dump());
    sqlite3_step(st.get());

    sqlite3_reset(st.get());
    bindp(st.get(), 1, "apiKeyOpenAI");
    bindp(st.get(), 2, s.apiKeyOpenAI);
    sqlite3_step(st.get());

    sqlite3_reset(st.get());
    bindp(st.get(), 1, "apiKeyAnthropic");
    bindp(st.get(), 2, s.apiKeyAnthropic);
    sqlite3_step(st.get());

    sqlite3_reset(st.get());
    bindp(st.get(), 1, "apiKeyGemini");
    bindp(st.get(), 2, s.apiKeyGemini);
    sqlite3_step(st.get());

    sqlite3_reset(st.get());
    bindp(st.get(), 1, "apiKeyGroq");
    bindp(st.get(), 2, s.apiKeyGroq);
    sqlite3_step(st.get());
}

Settings Database::loadSettings() {
    std::lock_guard lock(mutex_);
    Settings s;
    Stmt st(db_, "SELECT key,value FROM settings");
    while (sqlite3_step(st.get()) == SQLITE_ROW) {
        auto key = columnStr(st.get(), 0);
        auto val = columnStr(st.get(), 1);
        if (key == "searxngUrl") s.searxngUrl = val;
        else if (key == "defaultChatModel")
            s.defaultChatModel = json::parse(val).get<ModelRef>();
        else if (key == "defaultEmbeddingModel")
            s.defaultEmbeddingModel = json::parse(val).get<ModelRef>();
        else if (key == "apiKeyOpenAI") s.apiKeyOpenAI = val;
        else if (key == "apiKeyAnthropic") s.apiKeyAnthropic = val;
        else if (key == "apiKeyGemini") s.apiKeyGemini = val;
        else if (key == "apiKeyGroq") s.apiKeyGroq = val;
    }
    return s;
}

// ── Files ───────────────────────────────────────────────────────────────

void Database::insertFile(std::string const& id, std::string const& name,
                          std::string const& type, std::string const& path) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "INSERT INTO files (id,name,type,path) VALUES (?,?,?,?)");
    bindp(s.get(), 1, id);
    bindp(s.get(), 2, name);
    bindp(s.get(), 3, type);
    bindp(s.get(), 4, path);
    sqlite3_step(s.get());
}

void Database::linkFileToChat(std::string const& chatId, std::string const& fileId) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "INSERT OR IGNORE INTO chat_files (chat_id,file_id) VALUES (?,?)");
    bindp(s.get(), 1, chatId);
    bindp(s.get(), 2, fileId);
    sqlite3_step(s.get());
}

std::vector<std::string> Database::getFiles(std::string const& chatId) {
    std::lock_guard lock(mutex_);
    Stmt s(db_, "SELECT f.id FROM files f JOIN chat_files cf ON f.id=cf.file_id "
                "WHERE cf.chat_id=?");
    bindp(s.get(), 1, chatId);
    std::vector<std::string> out;
    while (sqlite3_step(s.get()) == SQLITE_ROW)
        out.push_back(columnStr(s.get(), 0));
    return out;
}

} // namespace perplexica
