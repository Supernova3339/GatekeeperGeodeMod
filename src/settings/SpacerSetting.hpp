#pragma once

#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>

class SpacerSetting final : public geode::SettingV3 {
    float m_height = 10.f;

public:
    static geode::Result<std::shared_ptr<geode::SettingV3>> parse(std::string key, std::string modID, matjson::Value const& json);

    float getHeight() const { return m_height; }

    bool load(matjson::Value const&) override { return true; }
    bool save(matjson::Value&) const override { return true; }
    bool isDefaultValue() const override { return true; }
    void reset() override {}
    geode::SettingNodeV3* createNode(float width) override;
};

class SpacerSettingNode final : public geode::SettingNodeV3 {
    bool init(std::shared_ptr<SpacerSetting> setting, float width);

    void onCommit() override {}
    void onResetToDefault() override {}

public:
    bool hasUncommittedChanges() const override { return false; }
    bool hasNonDefaultValue() const override { return false; }

    static SpacerSettingNode* create(std::shared_ptr<SpacerSetting> setting, float width);
};
