// Groq provider — OpenAI-API-shaped, just a different base URL.

#pragma once

#include "perplexica/models/providers/openai.h"

namespace perplexica {

class GroqModel : public OpenAIModel {
protected:
    [[nodiscard]] std::string baseUrl(ModelRef const& m) const override;
};

} // namespace perplexica
