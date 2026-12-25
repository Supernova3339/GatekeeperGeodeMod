#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Button.hpp>

namespace gatekeeper::ui {
namespace colors {
inline constexpr cocos2d::ccColor3B s_error { 235, 35, 52 };
inline constexpr cocos2d::ccColor3B s_success { 125, 255, 125 };
inline constexpr cocos2d::ccColor3B s_warning { 255, 200, 80 };
inline constexpr cocos2d::ccColor3B s_muted { 160, 160, 160 };
inline constexpr cocos2d::ccColor3B s_accepted { 130, 255, 130 };
inline constexpr cocos2d::ccColor3B s_denied { 255, 110, 110 };
}

struct SidebarLooks {
    cocos2d::CCNode* holder = nullptr;
    cocos2d::CCSprite* on = nullptr;
    cocos2d::CCSprite* off = nullptr;

    [[nodiscard]] static SidebarLooks fromFrame(std::string const& frame);

    explicit operator bool() const;
    void setLit(bool lit) const;
};

void addSidebarButton(FLAlertLayer* page, cocos2d::CCNode* icon, std::string id, geode::Function<void(geode::Button*)> onClick);

std::vector<geode::Ref<cocos2d::CCSprite>> createGrayCopies(cocos2d::CCNode* tab);

void showToast(geode::ZStringView text, geode::NotificationIcon icon = geode::NotificationIcon::None, float time = 1.f);

void showWelcome();
}
