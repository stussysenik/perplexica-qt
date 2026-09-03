// Minimal logger — replaces spdlog to avoid the fmt/GCC-13 constexpr
// incompatibility and keep the binary lean (< 30 MB budget).
//
// The header is intentionally free of <chrono> and <format> includes:
// those headers break under GCC 13's stricter namespace lookup when a
// user header is included from inside their own namespace (the system
// std::chrono / std::format get resolved as perplexica::std::...).
//
// Call sites pre-format with std::format() and pass the result:
//   perplexica::info(std::format("created {} for chat {}", id, chatId));
//
// For the common case of a bare string, pass it directly.

#pragma once

#include <string>
#include <string_view>

namespace perplexica {

enum class Level { Trace, Debug, Info, Warn, Error, Off };

void set_level(Level l);

void info(std::string_view msg);
void warn(std::string_view msg);
void error(std::string_view msg);
void debug(std::string_view msg);
void trace(std::string_view msg);

} // namespace perplexica
