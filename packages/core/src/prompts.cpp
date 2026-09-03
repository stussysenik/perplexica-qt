#include <format>
#include "perplexica/prompts.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

#include "perplexica/log.h"

namespace perplexica {

namespace fs = std::filesystem;

namespace {

struct Mapping {
    PromptName  name;
    const char* path; // relative to prompt root
};

constexpr Mapping kMappings[] = {
    {PromptName::SearchSystem,   "search/system.txt"},
    {PromptName::SearchSummary,  "search/summary.txt"},
    {PromptName::SearchRag,      "search/rag.txt"},
    {PromptName::MediaSystem,    "media/system.txt"},
    {PromptName::SuggestionSystem,   "suggestions/system.txt"},
    {PromptName::SuggestionFollowup, "suggestions/followup.txt"},
};

std::string readFile(fs::path const& p) {
    std::ifstream f(p);
    if (!f) throw std::runtime_error("cannot open prompt: " + p.string());
    return std::string{std::istreambuf_iterator<char>(f), {}};
}

} // namespace

PromptLibrary PromptLibrary::loadFromFile(std::string const& dir) {
    PromptLibrary lib;
    fs::path root{dir};

    for (auto const& m : kMappings) {
        auto p = root / m.path;
        try {
            lib.prompts[m.name] = readFile(p);
        } catch (std::exception const& e) {
            perplexica::warn(std::format("[prompts] {} — using empty fallback", e.what()));
            lib.prompts[m.name] = "";
        }
    }
    perplexica::info(std::format("[prompts] loaded {} templates from {}", lib.prompts.size()), dir);
    return lib;
}

std::string const& PromptLibrary::get(PromptName name) const {
    static const std::string kEmpty;
    auto it = prompts.find(name);
    return it != prompts.end() ? it->second : kEmpty;
}

} // namespace perplexica
