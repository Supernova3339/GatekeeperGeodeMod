#include "prefs.hpp"

using namespace geode::prelude;

namespace gatekeeper {

std::optional<int64_t> prefs::pollMinutes() {
    if (!get<"poll-enabled", bool>()) { return std::nullopt; }
    return get<"poll-minutes", int64_t>();
}

std::optional<std::string> prefs::apiUrl() {
    return get<"api-url", std::optional<std::string>>();
}

std::optional<std::string> prefs::apiHeader() {
    return get<"api-header", std::optional<std::string>>();
}

bool prefs::debug() {
    return get<"debug-logs", bool>();
}

bool prefs::logOnly() {
    return get<"log-only", bool>();
}

bool prefs::autoEnabled() {
    return Mod::get()->getSavedValue<bool>(saved::enabled, true);
}

bool prefs::welcomed() {
    return Mod::get()->getSavedValue<bool>(saved::welcomed, false);
}

bool prefs::automatic() {
    return autoEnabled() && welcomed() && !logOnly();
}

}
