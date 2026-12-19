#include "MessagePopup.hpp"

#include "../ui/notify.hpp"

using namespace geode::prelude;

constexpr float flagSize = 30.f;

MessagePopup* MessagePopup::create(std::string text, int accountID) {
    auto ret = new MessagePopup();
    if (ret->init(std::move(text), accountID)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool MessagePopup::init(std::string text, int accountID) {
    if (!Popup::init(CCSize { 340.f, 190.f })) { return false; }
    this->setID("message-popup"_spr);
    this->setTitle("Message");

    auto area = Label::createRich(std::move(text), "chatFont.fnt");
    area->setID("message-label"_spr);
    area->setAlignment(Label::Alignment::Center);
    area->setMaxWidth(m_size.width * .85f);
    m_mainLayer->addChildAtPosition(area, Anchor::Center);

    auto ok = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("OK"), [this](auto) {
        this->onClose(nullptr);
    });
    ok->setID("ok-button"_spr);
    m_buttonMenu->addChildAtPosition(ok, Anchor::Bottom, { 0.f, ok->getContentHeight() });

    if (accountID <= 0) { return true; }

    auto flag = CCSprite::createWithSpriteFrameName("GJ_reportBtn_001.png");
    if (!flag) {
        log::warn("couldn't find the report button sprite, no report button");
        return true;
    }
    limitNodeSize(flag, { flagSize, flagSize }, 1.f, .1f);

    auto report = CCMenuItemExt::createSpriteExtra(flag, [accountID](auto) {
        auto score = GameLevelManager::get()->userInfoForAccountID(accountID);
        if (!score) {
            notify::toast("Still sniffing out that player, try again!", NotificationIcon::Warning, 1.5f);
            return;
        }
        ReportPopup::createForUser(score)->show();
    });

    m_buttonMenu->addChildAtPosition(report, Anchor::BottomLeft, ccp(report->getContentWidth() * .3f, report->getContentHeight() * .3f));

    return true;
}
