#include <Geode/modify/MenuLayer.hpp>

#include "core/accept.hpp"
#include "core/welcome.hpp"
#include "data/prefs.hpp"
#include "settings/RegexSetting.hpp"
#include "settings/SpacerSetting.hpp"

using namespace geode::prelude;

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) { return false; }

        // wait until after loading screen, then show first-load alert
        this->runAction(CCSequence::create(
            CCDelayTime::create(.5f),
            CallFuncExt::create([] { welcome::maybeShow(); }),
            nullptr
        ));

        static bool checked = false;
        if (checked) { return true; }
        checked = true;

        // the first init is what starts the polling for all our yummy data
        auto_accept::init();
        if (prefs::automatic()) { auto_accept::start(); }

        return true;
    }
};

$on_mod(Loaded) {
    (void)Mod::get()->registerCustomSettingType("regex-list", &RegexSetting::parse);
    (void)Mod::get()->registerCustomSettingType("spacer", &SpacerSetting::parse);
    log::info("loaded, waiting for the main menu!!");
}
