// Prompt templates — data, not code. Loaded from disk at startup so agents
// can be tuned without recompilation. Mirrors src/lib/prompts/* 1:1.

#pragma once

#include <string>
#include <unordered_map>

namespace perplexica {

enum class PromptName {
    SearchSystem,
    SearchSummary,
    SearchRag,
    MediaSystem,
    SuggestionSystem,
    SuggestionFollowup,
};

struct PromptLibrary {
    std::unordered_map<PromptName, std::string> prompts;

    // Load all prompts from a directory tree:
    //   <dir>/search/system.txt, <dir>/search/summary.txt, ...
    static PromptLibrary loadFromFile(std::string const& dir);

    [[nodiscard]] std::string const& get(PromptName name) const;
};

} // namespace perplexica
