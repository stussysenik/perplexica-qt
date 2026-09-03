// ModelRegistry — resolves a (provider, key) pair to a concrete BaseModel.
// Owns provider singletons. Thread-safe for lookups.

#pragma once

#include "perplexica/models/base.h"

#include <functional>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace perplexica {

class ModelRegistry {
public:
    static ModelRegistry& instance();

    // Register a factory for a provider. Called at startup.
    void registerProvider(Provider p,
                          std::function<std::unique_ptr<BaseModel>()> factory);

    // Resolve a model ref to a concrete instance. Throws if unknown.
    [[nodiscard]] BaseModel& resolve(ModelRef const& ref);

    // Convenience: does this provider need an API key?
    [[nodiscard]] bool needsApiKey(Provider p) const;

private:
    ModelRegistry() = default;
    std::mutex mutex_;
    std::unordered_map<Provider, std::function<std::unique_ptr<BaseModel>()>> factories_;
};

// Helper: registers all built-in providers. Call once in main().
void registerBuiltInProviders();

} // namespace perplexica
