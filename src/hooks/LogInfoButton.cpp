#include <Geode/modify/InfoAlertButton.hpp>

using namespace geode::prelude;

// modify FRequestProfilePage's info pop so it shows different info on Request Log page
class $modify(LogInfoButton, InfoAlertButton) {
    void activate() override {
        auto custom = typeinfo_cast<CCBool*>(this->getUserObject("custom-info"_spr));
        if (!custom || !custom->getValue()) { return InfoAlertButton::activate(); }

        FLAlertLayer::create(
            nullptr,
            "Request Log",
            "Every request that got dealt with, <cy>newest first</c>.\n"
            "The mod did these for you, tap an icon to see why! :3\n"
            "<cb>Bot</c> is your settings, the <cg>funnel</c> is a regex list, the <cy>globe</c> is for if it was handled by your API.\n"
            "The <cr>trash</c> in the bottom left clears the current <cp>Request Log</c> activity.\n"
            "The <cj>envelope</c> shows what they have wrote for their message!",
            "OK",
            nullptr,
            420.f
        )->show();
    }
};
