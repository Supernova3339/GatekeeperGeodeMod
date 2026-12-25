#pragma once

#include <Geode/Geode.hpp>
#include <unordered_set>

namespace gatekeeper::history {
struct Entry {
    std::string name;
    bool hadMessage = false;
    std::string message;
    int64_t time = 0;
    int accountID = 0;
    int iconID = 1;
    IconType iconType = IconType::Cube;
    int color1 = 0;
    int color2 = 3;
    int color3 = 0;
    bool glow = false;
    bool denied = false;
    bool automatic = true;
    bool api = false;
    bool regex = false;
    std::string reason;

    void setLook(GJUserScore* score);
    void copyLook(Entry const& other);
};
}

template <>
struct matjson::Serialize<gatekeeper::history::Entry> {
    static matjson::Value toJson(gatekeeper::history::Entry const& value) {
        return matjson::makeObject({
            { "name", value.name },
            { "message", value.hadMessage },
            { "text", value.message },
            { "time", value.time },
            { "account", value.accountID },
            { "icon", value.iconID },
            { "icon-type", static_cast<int>(value.iconType) },
            { "color1", value.color1 },
            { "color2", value.color2 },
            { "color3", value.color3 },
            { "glow", value.glow },
            { "denied", value.denied },
            { "auto", value.automatic },
            { "api", value.api },
            { "regex", value.regex },
            { "reason", value.reason },
        });
    }

    static geode::Result<gatekeeper::history::Entry> fromJson(matjson::Value const& value) {
        return geode::Ok(gatekeeper::history::Entry {
            .name = value["name"].asString().unwrapOr("Unknown"),
            .hadMessage = value["message"].asBool().unwrapOr(false),
            .message = value["text"].asString().unwrapOr(""),
            .time = static_cast<int64_t>(value["time"].asInt().unwrapOr(0)),
            .accountID = static_cast<int>(value["account"].asInt().unwrapOr(0)),
            .iconID = static_cast<int>(value["icon"].asInt().unwrapOr(1)),
            .iconType = static_cast<IconType>(value["icon-type"].asInt().unwrapOr(0)),
            .color1 = static_cast<int>(value["color1"].asInt().unwrapOr(0)),
            .color2 = static_cast<int>(value["color2"].asInt().unwrapOr(3)),
            .color3 = static_cast<int>(value["color3"].asInt().unwrapOr(0)),
            .glow = value["glow"].asBool().unwrapOr(false),
            .denied = value["denied"].asBool().unwrapOr(false),
            .automatic = value["auto"].asBool().unwrapOr(true),
            .api = value["api"].asBool().unwrapOr(false),
            .regex = value["regex"].asBool().unwrapOr(false),
            .reason = value["reason"].asString().unwrapOr(""),
        });
    }
};

namespace gatekeeper::history {
[[nodiscard]] std::vector<Entry> load();

void add(Entry entry);

void refresh(GJUserScore* score);

[[nodiscard]] std::unordered_set<int> knownLooks();

void clear();
}
