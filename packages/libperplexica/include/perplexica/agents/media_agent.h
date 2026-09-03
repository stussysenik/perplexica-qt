// MediaAgent — analyzes uploaded images/videos and answers questions
// about them using a vision-capable model.

#pragma once

#include "perplexica/agents/session.h"
#include "perplexica/models/base.h"
#include "perplexica/prompts.h"
#include "perplexica/types.h"

#include <string>
#include <vector>

namespace perplexica {

struct MediaConfig {
    ModelRef      chatModel;
    PromptLibrary prompts;
};

class MediaAgent {
public:
    explicit MediaAgent(MediaConfig config);

    void analyzeAsync(std::string const& sessionId,
                      std::string const& question,
                      std::vector<std::string> const& fileIds);

private:
    MediaConfig config_;
};

} // namespace perplexica
