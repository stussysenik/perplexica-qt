// Perplexica server — HTTP + SSE API for the AI answering engine.
// Routes:
//   POST /api/chat        → SSE stream of research blocks
//   GET  /api/discover    → trending news
//   GET  /api/library     → chat history list
//   GET  /api/library/:id → single chat with messages + sources
//   GET  /api/settings    → current settings
//   PUT  /api/settings    → update settings
//   GET  /api/health      → liveness probe

#include <format>
#include "perplexica/db/database.h"
#include "perplexica/models/registry.h"
#include "perplexica/prompts.h"

#include "controllers/chat_controller.h"
#include "controllers/discover_controller.h"
#include "controllers/library_controller.h"
#include "controllers/settings_controller.h"

#include <httplib.h>

#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>

#include "perplexica/log.h"

using namespace perplexica;

namespace {

std::string_view envOr(const char* name, std::string_view fallback) {
    if (auto* v = std::getenv(name)) return v;
    return fallback;
}

} // namespace

int main(int argc, char** argv) {
    perplexica::set_level(perplexica::Level::Info);
    perplexica::info("╔══════════════════════════════════════╗");
    perplexica::info("║  Perplexica — AI answering engine    ║");
    perplexica::info("║  C++ / Qt+QML rewrite                ║");
    perplexica::info("╚══════════════════════════════════════╝");

    // ── Config from environment ───────────────────────────────────────
    auto port = std::stoi(std::string(envOr("PERPLEXICA_PORT", "3000")));
    auto dbPath = std::string(envOr("PERPLEXICA_DB", "perplexica.db"));
    auto promptDir = std::string(envOr("PERPLEXICA_PROMPTS", "../prompts"));

    // ── Init subsystems ───────────────────────────────────────────────
    registerBuiltInProviders();
    auto prompts = PromptLibrary::loadFromFile(promptDir);
    Database db(dbPath);
    auto settings = db.loadSettings();

    // ── Controllers ───────────────────────────────────────────────────
    ChatController chat{{db, prompts, settings}};
    DiscoverController discover{settings.searxngUrl};
    LibraryController library{db};
    SettingsController settingsCtl{settings};

    // ── HTTP server ───────────────────────────────────────────────────
    httplib::Server server;

    // CORS — allow the QML frontend / any origin.
    server.set_pre_routing_handler([](auto const& req, auto& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.set_header("Access-Control-Allow-Methods", "GET,POST,PUT,OPTIONS");
        if (req.method == "OPTIONS")
            return httplib::Server::HandlerResponse::Handled;
        return httplib::Server::HandlerResponse::Unhandled;
    });

    server.Post("/api/chat", [&](auto const& req, auto& res) {
        res.set_header("Content-Type", "text/event-stream");
        res.set_header("Cache-Control", "no-cache, no-transform");
        res.set_header("Connection", "keep-alive");

        // cpp-httplib streaming: set_content_provider with chunked.
        res.set_chunked_content_provider(
            "text/event-stream",
            [&](size_t /*offset*/, httplib::DataSink& sink) {
                auto body = req.body;
                chat.handle(body, [&](std::string const& event) {
                    sink.write(event.data(), event.size());
                });
                // Keep the stream open while the agent works.
                // The chat controller signals completion via [DONE].
                while (!sink.is_writable()) std::this_thread::yield();
                sink.done();
                return true;
            });
    });

    server.Get("/api/discover", [&](auto const& /*req*/, auto& res) {
        res.set_content(discover.handle(), "application/json");
    });

    server.Get("/api/library", [&](auto const& /*req*/, auto& res) {
        res.set_content(library.list(), "application/json");
    });

    server.Get(R"(/api/library/(\w+))", [&](auto const& req, auto& res) {
        res.set_content(library.get(req.matches[1]), "application/json");
    });

    server.Get("/api/settings", [&](auto const& /*req*/, auto& res) {
        res.set_content(settingsCtl.get(), "application/json");
    });

    server.Put("/api/settings", [&](auto const& req, auto& res) {
        res.set_content(settingsCtl.update(req.body), "application/json");
    });

    server.Get("/api/health", [&](auto const& /*req*/, auto& res) {
        res.set_content(R"({"status":"ok"})", "application/json");
    });

    perplexica::info(std::format("server listening on http://0.0.0.0:{}", port));
    server.listen("0.0.0.0", port);
    return 0;
}
