#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>

namespace gatekeeper::ui {
class RegexPopup final : public geode::Popup {
    std::vector<std::string> m_lines;
    std::vector<cocos2d::CCSprite*> m_icons;
    std::string m_example;
    std::string m_test;
    geode::Function<void(std::vector<std::string>)> m_onChange;
    geode::ScrollLayer* m_scroll = nullptr;
    geode::Label* m_empty = nullptr;
    geode::Label* m_summary = nullptr;

    bool init(std::string title, std::string example, std::vector<std::string> lines, geode::Function<void(std::vector<std::string>)> onChange);
    void rebuild(bool toBottom = false);
    void updateMarks();
    void changed();

public:
    static RegexPopup* create(std::string title, std::string example, std::vector<std::string> lines, geode::Function<void(std::vector<std::string>)> onChange);
};
}
