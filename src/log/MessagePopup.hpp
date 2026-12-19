#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

class MessagePopup final : public geode::Popup {
    bool init(std::string text, int accountID);

public:
    static MessagePopup* create(std::string text, int accountID);
};
