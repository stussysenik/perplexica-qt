// Ollama provider — local-first, no API key needed.
// Talks to the Ollama HTTP API (default http://localhost:11434).

#pragma once

#include "perplexica/models/base.h"
#include "perplexica/models/http.h"

namespace perplexica {

class OllamaModel : public BaseModel {
public:
    Provider provider() const override;
    ChatResult chat(ChatOptions const& opts) override;
    void chatStream(ChatOptions const& opts, StreamCallback onDelta) override;
    std::future<std::vector<float>>
    embedAsync(std::string const& text) override;

private:
    HttpClient http_;
    [[nodiscard]] std::string baseUrl(ModelRef const& m) const;
};

} // namespace perplexica
