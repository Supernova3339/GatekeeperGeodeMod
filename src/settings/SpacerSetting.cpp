#include "SpacerSetting.hpp"

using namespace geode::prelude;

Result<std::shared_ptr<SettingV3>> SpacerSetting::parse(std::string key, std::string modID, matjson::Value const& json) {
    auto ret = std::make_shared<SpacerSetting>();
    auto root = checkJson(json, "SpacerSetting");
    ret->init(std::move(key), std::move(modID), root);
    root.has("height").into(ret->m_height);
    root.checkUnknownKeys();
    return root.ok(std::static_pointer_cast<SettingV3>(ret));
}

float SpacerSetting::getHeight() const { return m_height; }

bool SpacerSetting::load(matjson::Value const&) { return true; }
bool SpacerSetting::save(matjson::Value&) const { return true; }
bool SpacerSetting::isDefaultValue() const { return true; }
void SpacerSetting::reset() {}

SettingNodeV3* SpacerSetting::createNode(float width) {
    return SpacerSettingNode::create(std::static_pointer_cast<SpacerSetting>(shared_from_this()), width);
}

void SpacerSettingNode::onCommit() {}
void SpacerSettingNode::onResetToDefault() {}
bool SpacerSettingNode::hasUncommittedChanges() const { return false; }
bool SpacerSettingNode::hasNonDefaultValue() const { return false; }

bool SpacerSettingNode::init(std::shared_ptr<SpacerSetting> setting, float width) {
    if (!SettingNodeV3::init(setting, width)) { return false; }

    this->getNameMenu()->setVisible(false);
    this->getButtonMenu()->setVisible(false);
    this->getBG()->setVisible(false);
    this->setContentHeight(setting->getHeight());
    return true;
}

SpacerSettingNode* SpacerSettingNode::create(std::shared_ptr<SpacerSetting> setting, float width) {
    auto ret = new SpacerSettingNode();
    if (ret->init(setting, width)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
