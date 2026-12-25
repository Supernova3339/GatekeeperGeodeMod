#include "settings.hpp"

#include <Geode/ui/Button.hpp>

#include "../core/filter.hpp"
#include "../ui/nodes/RegexPopup.hpp"
#include "../ui/ui.hpp"

using namespace geode::prelude;

namespace gatekeeper {

Result<std::shared_ptr<SettingV3>> RegexSetting::parse(std::string key, std::string modID, matjson::Value const& json) {
    auto ret = std::make_shared<RegexSetting>();
    auto root = checkJson(json, "RegexSetting");
    ret->parseBaseProperties(key, modID, root);
    root.has("example").into(ret->m_example);
    root.checkUnknownKeys();
    return root.ok(std::static_pointer_cast<SettingV3>(ret));
}

SettingNodeV3* RegexSetting::createNode(float width) {
    return RegexSettingNode::create(std::static_pointer_cast<RegexSetting>(shared_from_this()), width);
}

bool RegexSettingNode::init(std::shared_ptr<RegexSetting> setting, float width) {
    if (!SettingValueNodeV3::init(setting, width)) { return false; }

    m_row = CCNode::create();
    m_row->setID("row"_spr);
    m_row->setAnchorPoint({ .5f, .5f });
    m_row->setContentSize({ width / 2.f, 20.f });
    m_row->setLayout(RowLayout::create()
        ->setAxisAlignment(AxisAlignment::Center)
        ->setGap(8.f)
        ->setAutoScale(false));

    m_count = Label::create("", "bigFont.fnt");
    m_count->setID("count-label"_spr);
    m_count->setScale(.4f);
    m_row->addChild(m_count);

    auto sprite = ButtonSprite::create("Edit", "bigFont.fnt", "GJ_button_04.png", .6f);
    m_edit = Button::createWithNode(sprite, [this](Button*) {
        WeakRef<RegexSettingNode> self = this;
        auto setting = this->getSetting();
        ui::RegexPopup::create(setting->getDisplayName(), setting->getExample(), this->getValue(), [self](std::vector<std::string> lines) {
            if (auto node = self.lock()) { node->setValue(std::move(lines), nullptr); }
        })->show();
    });
    m_edit->setID("edit-button"_spr);
    m_edit->setScale(.7f);
    m_row->addChild(m_edit);

    this->getButtonMenu()->addChildAtPosition(m_row, Anchor::Center);

    this->updateState(nullptr);
    return true;
}

void RegexSettingNode::updateState(CCNode* invoker) {
    SettingValueNodeV3::updateState(invoker);

    auto lines = this->getValue();
    auto broken = std::ranges::count_if(lines, [](std::string const& line) {
        return filter::problem(line).has_value();
    });

    auto text = lines.empty() ? "None yet" : fmt::format("{} {}", lines.size(), lines.size() == 1 ? "pattern" : "patterns");
    if (broken > 0) { text += fmt::format(", {} broken", broken); }

    bool enabled = this->getSetting()->shouldEnable();
    m_count->setText(text);
    m_count->setColor(broken > 0 ? ui::colors::s_error : ccWHITE);
    m_count->setOpacity(enabled ? 255 : 155);
    m_edit->setEnabled(enabled);
    m_edit->setOpacity(enabled ? 255 : 155);
    m_edit->setColor(enabled ? ccWHITE : ccGRAY);
    m_row->updateLayout();
}

std::string const& RegexSetting::getExample() const { return m_example; }

RegexSettingNode* RegexSettingNode::create(std::shared_ptr<RegexSetting> setting, float width) {
    auto ret = new RegexSettingNode();
    if (ret->init(setting, width)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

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

}
