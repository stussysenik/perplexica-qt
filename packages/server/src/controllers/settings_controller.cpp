#include "controllers/settings_controller.h"

#include <nlohmann/json.hpp>

namespace perplexica {

using json = nlohmann::json;

SettingsController::SettingsController(Settings& settings)
    : settings_(settings) {}

std::string SettingsController::get() const {
    return json(settings_).dump();
}

std::string SettingsController::update(std::string const& body) {
    try {
        auto j = json::parse(body);
        settings_ = j.get<Settings>();
        return json({{"ok", true}, {"settings", settings_}}).dump();
    } catch (std::exception const& e) {
        return json({{"ok", false}, {"error", e.what()}}).dump();
    }
}

} // namespace perplexica
