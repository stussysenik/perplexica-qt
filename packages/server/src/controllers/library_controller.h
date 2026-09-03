// Library controller — GET /api/library returns chat history,
// GET /api/library/:id returns a single chat with messages.

#pragma once

#include "perplexica/db/database.h"

namespace perplexica {

class LibraryController {
public:
    explicit LibraryController(Database& db);

    [[nodiscard]] std::string list() const;
    [[nodiscard]] std::string get(std::string const& chatId) const;

private:
    Database& db_;
};

} // namespace perplexica
