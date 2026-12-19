#pragma once

#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>

class RegexSetting final : public geode::SettingBaseValueV3<std::vector<std::string>> {
    std::string m_example;

public:
    static geode::Result<std::shared_ptr<geode::SettingV3>> parse(std::string key, std::string modID, matjson::Value const& json);

    std::string const& getExample() const { return m_example; }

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
