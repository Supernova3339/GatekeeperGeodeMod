#include <Geode/modify/MenuLayer.hpp>

#include "core/AutoAccept.hpp"
#include "data/prefs.hpp"
#include "settings/settings.hpp"
#include "ui/ui.hpp"

using namespace geode::prelude;
using namespace gatekeeper;

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) { return false; }

        // wait until after loading screen, then show first-load alert
        this->runAction(CCSequence::create(
            CCDelayTime::create(.5f),
            CallFuncExt::create([] { ui::showWelcome(); }),
            nullptr
        ));

        static bool checked = false;
        if (checked) { return true; }
        checked = true;

        // the first init is what starts the polling for all our yummy data
        AutoAccept::get();
        if (prefs::automatic()) { AutoAccept::get()->start(); }

        return true;
    }
};

$on_mod(Loaded) {
    (void)Mod::get()->registerCustomSettingType("regex-list", &RegexSetting::parse);
    (void)Mod::get()->registerCustomSettingType("spacer", &SpacerSetting::parse);
    log::info("loaded, waiting for the main menu!!");
}
