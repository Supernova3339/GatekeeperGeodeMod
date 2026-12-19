#pragma once

#include <Geode/Geode.hpp>
#include <hiimjasmine00.optional_settings/OptionalSettings.hpp>

namespace prefs::saved {
inline constexpr auto enabled = "enabled";
inline constexpr auto welcomed = "welcomed";
inline constexpr auto history = "history";
inline constexpr auto looks = "looks";
}

namespace prefs {
// I need to do this as we are polling!
template <geode::utils::string::ConstexprString S, typename T>
[[nodiscard]] inline T const& get() {
    static T value = (
        geode::listenForSettingChanges<T>(S.data(), [](T v) {
            value = v;
        }),
        geode::Mod::get()->getSettingValue<T>(S.data())
    );

    return value;
}

[[nodiscard]] inline std::optional<int64_t> pollMinutes() {
    if (!get<"poll-enabled", bool>()) { return std::nullopt; }
    return get<"poll-minutes", int64_t>();
}

[[nodiscard]] inline std::optional<std::string> apiUrl() {
    return get<"api-url", std::optional<std::string>>();
}

[[nodiscard]] inline std::optional<std::string> apiHeader() {
    return get<"api-header", std::optional<std::string>>();
}

[[nodiscard]] inline bool debug() {
    return get<"debug-logs", bool>();
}

template <typename... Args>
void trace(geode::format::FmtStr<Args...> message, Args&&... args) {
    if (debug()) { geode::log::info(message, std::forward<Args>(args)...); }
}

[[nodiscard]] inline bool logOnly() {
    return get<"log-only", bool>();
}

[[nodiscard]] inline bool autoEnabled() {
    return geode::Mod::get()->getSavedValue<bool>(saved::enabled, true);
}

[[nodiscard]] inline bool welcomed() {
    return geode::Mod::get()->getSavedValue<bool>(saved::welcomed, false);
}

[[nodiscard]] inline bool automatic() {
    return autoEnabled() && welcomed() && !logOnly();
}
}
