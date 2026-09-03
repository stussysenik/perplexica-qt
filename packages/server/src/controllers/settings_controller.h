// Settings controller — GET/PUT /api/settings.

#pragma once

#include "perplexica/types.h"

namespace perplexica {

class SettingsController {
public:
    explicit SettingsController(Settings& settings);

    [[nodiscard]] std::string get() const;
    [[nodiscard]] std::string update(std::string const& body);

private:
    Settings& settings_;
};

} // namespace perplexica
