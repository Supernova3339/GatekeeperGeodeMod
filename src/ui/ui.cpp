#include "ui.hpp"

#include <fryy_55.amber/classes/QuickNotification.hpp>

using namespace geode::prelude;

// node ids moves the tabs into left-menu, 35x35 with 2 between them
constexpr float tabSize = 35.f;
constexpr float tabGap = 2.f;

static bool isShownUnder(CCNode* node, CCNode* root) {
    for (; node; node = node->getParent()) {
        if (!node->isVisible()) { return false; }
        if (node == root) { return true; }
    }
    return true;
}

static void collectSprites(CCNode* node, std::vector<CCSprite*>& out) {
    if (auto sprite = typeinfo_cast<CCSprite*>(node)) { out.push_back(sprite); }
    if (!node->getChildren()) { return; }
    for (auto child : CCArrayExt<CCNode*>(node->getChildren())) { collectSprites(child, out); }
}

gatekeeper::ui::SidebarLooks::operator bool() const { return holder != nullptr; }

void gatekeeper::ui::SidebarLooks::setLit(bool lit) const {
    on->setVisible(lit);
    off->setVisible(!lit);
}

gatekeeper::ui::SidebarLooks gatekeeper::ui::SidebarLooks::fromFrame(std::string const& frame) {
    auto on = CCSprite::createWithSpriteFrameName(frame.c_str());
    auto off = CCSpriteGrayscale::createWithSpriteFrameName(frame.c_str());
    if (!on || !off) {
        log::error("couldn't find resource {} :(", frame);
        return {};
    }

    auto holder = CCNode::create();
    holder->setContentSize({ tabSize, tabSize });

    auto place = [holder](CCSprite* look) {
        // the sprite is drawn off a bigger button (face is 134px, the tabs' is 97px) and sits slightly off from center. - info gathered from vibedecomp & devtools
        look->setScale(97.f / 134.f);
        holder->addChildAtPosition(look, Anchor::Center, { 0.41f, -0.13f });
    };
    place(on);
    place(off);

    return { holder, on, off };
}

void gatekeeper::ui::addSidebarButton(FLAlertLayer* page, CCNode* icon, std::string id, geode::Function<void(Button*)> onClick) {
    auto tabs = page->m_mainLayer->getChildByID("left-menu");
    if (!tabs) {
        log::warn("couldn't find the left menu, not adding the button");
        return;
    }

    auto button = Button::createWithNode(icon, std::move(onClick));
    button->setID(std::move(id));
    button->setScaleMultiplier(1.2f);
    tabs->addChild(button);

    // the column is only as tall as what the game put in it, we squish everything if we don't make room (like we did with Settings Search)
    float count = static_cast<float>(tabs->getChildrenCount());
    float needed = count * tabSize + (count - 1.f) * tabGap;
    if (tabs->getContentHeight() < needed) { tabs->setContentSize({ tabs->getContentWidth(), needed }); }
    tabs->updateLayout();

    // the popup's touch blocker eats our clicks otherwise - might be vore!!
    handleTouchPriority(page);
}

std::vector<Ref<CCSprite>> gatekeeper::ui::createGrayCopies(CCNode* tab) {
    std::vector<CCSprite*> sprites;
    collectSprites(tab, sprites);

    std::vector<Ref<CCSprite>> copies;
    for (auto sprite : sprites) {
        if (!isShownUnder(sprite, tab)) { continue; }

        auto copy = CCSpriteGrayscale::createWithSpriteFrame(sprite->displayFrame());
        if (!copy) { continue; }

        copy->setAnchorPoint(sprite->getAnchorPoint());
        copy->setPosition(sprite->getPosition());
        copy->setScaleX(sprite->getScaleX());
        copy->setScaleY(sprite->getScaleY());
        copy->setRotation(sprite->getRotation());
        copy->setFlipX(sprite->isFlipX());
        copy->setFlipY(sprite->isFlipY());
        sprite->getParent()->addChild(copy, sprite->getZOrder() + 1);
        copies.emplace_back(copy);
    }
    return copies;
}

void gatekeeper::ui::showToast(geode::ZStringView text, geode::NotificationIcon icon, float time) {
    if (auto note = amber::QuickNotification::create(text, icon, time)) { note->show(); }
}
