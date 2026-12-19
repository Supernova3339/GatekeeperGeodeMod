#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Button.hpp>

namespace sidebar {
struct Looks {
    cocos2d::CCNode* holder = nullptr;
    cocos2d::CCSprite* on = nullptr;
    cocos2d::CCSprite* off = nullptr;

    explicit operator bool() const { return holder != nullptr; }

    void setLit(bool lit) const {
        on->setVisible(lit);
        off->setVisible(!lit);
    }
};

[[nodiscard]] Looks createLooks(std::string const& frame);

void addButton(FLAlertLayer* page, cocos2d::CCNode* icon, std::string id, geode::Function<void(geode::Button*)> onClick);

std::vector<geode::Ref<cocos2d::CCSprite>> grayCopies(cocos2d::CCNode* tab);
}
