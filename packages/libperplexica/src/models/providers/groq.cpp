#include "perplexica/models/providers/groq.h"

#include <cstdlib>

namespace perplexica {

std::string GroqModel::baseUrl(ModelRef const& m) const {
    if (!m.baseUrl.empty()) return m.baseUrl;
    if (auto* env = std::getenv("GROQ_BASE_URL")) return env;
    return "https://api.groq.com/openai/v1";
}

} // namespace perplexica
