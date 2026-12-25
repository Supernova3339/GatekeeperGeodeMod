#pragma once

#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>

namespace gatekeeper {
class RegexSetting final : public geode::SettingBaseValueV3<std::vector<std::string>> {
    std::string m_example;

public:
    static geode::Result<std::shared_ptr<geode::SettingV3>> parse(std::string key, std::string modID, matjson::Value const& json);

    std::string const& getExample() const;

    geode::SettingNodeV3* createNode(float width) override;
};

class RegexSettingNode final : public geode::SettingValueNodeV3<RegexSetting> {
    cocos2d::CCNode* m_row = nullptr;
    geode::Label* m_count = nullptr;
    geode::Button* m_edit = nullptr;

    bool init(std::shared_ptr<RegexSetting> setting, float width);
    void updateState(cocos2d::CCNode* invoker) override;

public:
    static RegexSettingNode* create(std::shared_ptr<RegexSetting> setting, float width);
};

class SpacerSetting final : public geode::SettingV3 {
    float m_height = 10.f;

public:
    static geode::Result<std::shared_ptr<geode::SettingV3>> parse(std::string key, std::string modID, matjson::Value const& json);

    float getHeight() const;

    bool load(matjson::Value const&) override;
    bool save(matjson::Value&) const override;
    bool isDefaultValue() const override;
    void reset() override;
    geode::SettingNodeV3* createNode(float width) override;
};

class SpacerSettingNode final : public geode::SettingNodeV3 {
    bool init(std::shared_ptr<SpacerSetting> setting, float width);

    void onCommit() override;
    void onResetToDefault() override;

public:
    bool hasUncommittedChanges() const override;
    bool hasNonDefaultValue() const override;

    static SpacerSettingNode* create(std::shared_ptr<SpacerSetting> setting, float width);
};
}
