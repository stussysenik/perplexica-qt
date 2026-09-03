// Logger implementation — isolated in its own TU so <chrono> and <cstdio>
// don't leak into the headers that every translation unit includes.

#include "perplexica/log.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <mutex>

namespace perplexica {

namespace {

Level gLevel = Level::Info;
std::mutex gMutex;

constexpr std::string_view levelStr(Level l) {
    switch (l) {
        case Level::Trace: return "TRACE";
        case Level::Debug: return "DEBUG";
        case Level::Info:  return "INFO ";
        case Level::Warn:  return "WARN ";
        case Level::Error: return "ERROR";
        case Level::Off:   return "OFF";
    }
    return "?";
}

constexpr char const* levelColor(Level l) {
    switch (l) {
        case Level::Trace: return "\033[90m";
        case Level::Debug: return "\033[36m";
        case Level::Info:  return "\033[32m";
        case Level::Warn:  return "\033[33m";
        case Level::Error: return "\033[31m";
        case Level::Off:   return "";
    }
    return "";
}

void log(Level lvl, std::string_view msg) {
    if (lvl < gLevel) return;
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  now.time_since_epoch()) % 1000;
    std::tm tm_buf;
    localtime_r(&t, &tm_buf);

    std::lock_guard lock(gMutex);
    std::printf("%s[%02d:%02d:%02d.%03ld %s] %.*s\033[0m\n",
                levelColor(lvl),
                tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec,
                static_cast<long>(ms.count()),
                levelStr(lvl).data(),
                static_cast<int>(msg.size()), msg.data());
    std::fflush(stdout);
}

} // namespace

void set_level(Level l) { gLevel = l; }

void info(std::string_view msg)  { log(Level::Info, msg); }
void warn(std::string_view msg)  { log(Level::Warn, msg); }
void error(std::string_view msg) { log(Level::Error, msg); }
void debug(std::string_view msg) { log(Level::Debug, msg); }
void trace(std::string_view msg) { log(Level::Trace, msg); }

} // namespace perplexica
