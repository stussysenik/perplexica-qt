// OpenAI-compatible provider — covers OpenAI, Groq, and any
// OpenAI-API-shaped endpoint. Provider field selects base URL + key env.

#pragma once

#include "perplexica/models/base.h"
#include "perplexica/models/http.h"

namespace perplexica {

class OpenAIModel : public BaseModel {
public:
    Provider provider() const override;
    ChatResult chat(ChatOptions const& opts) override;
    void chatStream(ChatOptions const& opts, StreamCallback onDelta) override;
    std::string apiKey(ModelRef const& model) const override;

protected:
    HttpClient http_;
    [[nodiscard]] virtual std::string baseUrl(ModelRef const& m) const;
};

} // namespace perplexica
