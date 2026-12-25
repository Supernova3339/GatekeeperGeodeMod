#pragma once

#include <Geode/Geode.hpp>
#include <hiimjasmine00.optional_settings/OptionalSettings.hpp>

namespace gatekeeper::prefs::saved {
inline constexpr auto enabled = "enabled";
inline constexpr auto welcomed = "welcomed";
inline constexpr auto history = "history";
inline constexpr auto looks = "looks";
}

namespace gatekeeper::prefs {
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

[[nodiscard]] std::optional<int64_t> pollMinutes();
[[nodiscard]] std::optional<std::string> apiUrl();
[[nodiscard]] std::optional<std::string> apiHeader();
[[nodiscard]] bool debug();

template <typename... Args>
void trace(geode::format::FmtStr<Args...> message, Args&&... args) {
    if (debug()) { geode::log::info(message, std::forward<Args>(args)...); }
}

[[nodiscard]] bool logOnly();
[[nodiscard]] bool autoEnabled();
[[nodiscard]] bool welcomed();
[[nodiscard]] bool automatic();
}
