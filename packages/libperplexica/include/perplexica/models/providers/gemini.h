// Google Gemini provider — uses the generativeai endpoint.

#pragma once

#include "perplexica/models/base.h"
#include "perplexica/models/http.h"

namespace perplexica {

class GeminiModel : public BaseModel {
public:
    Provider provider() const override;
    ChatResult chat(ChatOptions const& opts) override;
    void chatStream(ChatOptions const& opts, StreamCallback onDelta) override;
    std::string apiKey(ModelRef const& model) const override;

private:
    HttpClient http_;
};

} // namespace perplexica
