#include <format>
#include "perplexica/models/registry.h"

#include <stdexcept>

#include "perplexica/log.h"

// Provider includes — registered by registerBuiltInProviders().
#include "perplexica/models/providers/ollama.h"
#include "perplexica/models/providers/openai.h"
#include "perplexica/models/providers/anthropic.h"
#include "perplexica/models/providers/gemini.h"
#include "perplexica/models/providers/groq.h"

namespace perplexica {

ModelRegistry& ModelRegistry::instance() {
    static ModelRegistry r;
    return r;
}

void ModelRegistry::registerProvider(
    Provider p, std::function<std::unique_ptr<BaseModel>()> factory) {
    std::lock_guard lock(mutex_);
    factories_[p] = std::move(factory);
    perplexica::debug(std::format("[registry] registered provider {}", static_cast<int>(p)));
}

BaseModel& ModelRegistry::resolve(ModelRef const& ref) {
    std::lock_guard lock(mutex_);
    auto it = factories_.find(ref.provider);
    if (it == factories_.end())
        throw std::runtime_error("unknown provider");
    // Providers are lightweight stateless handles; recreate per call.
    auto model = it->second();
    // Transfer ownership to a static cache keyed by provider to avoid leaks.
    static thread_local std::unordered_map<Provider, std::unique_ptr<BaseModel>> cache;
    if (!cache[ref.provider]) cache[ref.provider] = std::move(model);
    return *cache[ref.provider];
}

bool ModelRegistry::needsApiKey(Provider p) const {
    return p != Provider::Ollama && p != Provider::Lemonade;
}

void registerBuiltInProviders() {
    auto& r = ModelRegistry::instance();
    r.registerProvider(Provider::Ollama, [] { return std::make_unique<OllamaModel>(); });
    r.registerProvider(Provider::OpenAI, [] { return std::make_unique<OpenAIModel>(); });
    r.registerProvider(Provider::Anthropic, [] { return std::make_unique<AnthropicModel>(); });
    r.registerProvider(Provider::Gemini, [] { return std::make_unique<GeminiModel>(); });
    r.registerProvider(Provider::Groq, [] { return std::make_unique<GroqModel>(); });
    r.registerProvider(Provider::OpenAICompatible, [] { return std::make_unique<OpenAIModel>(); });
    r.registerProvider(Provider::Lemonade, [] { return std::make_unique<OllamaModel>(); });
    perplexica::info("[registry] all built-in providers registered");
}

} // namespace perplexica
