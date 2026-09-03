// Chat controller — handles POST /api/chat with SSE streaming.
// Validates the request, spins up a SearchAgent, and forwards session
// events to the client as newline-delimited JSON.

#pragma once

#include "perplexica/agents/search_agent.h"
#include "perplexica/db/database.h"
#include "perplexica/types.h"

#include <string>

namespace perplexica {

struct ChatControllerConfig {
    Database&     db;
    PromptLibrary prompts;
    Settings      settings;
};

class ChatController {
public:
    explicit ChatController(ChatControllerConfig config);

    // Handle a chat request. Returns the SSE stream body (called by the route).
    // `onEvent` is invoked for each event; the route writes it to the client.
    void handle(std::string const& body,
                std::function<void(std::string const& event)> const& onEvent);

private:
    ChatControllerConfig config_;
};

} // namespace perplexica
