// SuggestionAgent — generates follow-up questions based on a completed
// search session. Returns a JSON array of strings.

#pragma once

#include "perplexica/agents/session.h"
#include "perplexica/models/base.h"
#include "perplexica/prompts.h"
#include "perplexica/types.h"

#include <string>
#include <vector>

namespace perplexica {

struct SuggestionConfig {
    ModelRef      chatModel;
    PromptLibrary prompts;
};

class SuggestionAgent {
public:
    explicit SuggestionAgent(SuggestionConfig config);

    // Generate follow-up questions for a given query + context.
    void generateAsync(std::string const& sessionId,
                       std::string const& query,
                       std::string const& context);

private:
    SuggestionConfig config_;
};

} // namespace perplexica
