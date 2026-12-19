#include <Geode/modify/FriendsProfilePage.hpp>

#include "../core/accept.hpp"
#include "../data/prefs.hpp"
#include "../ui/notify.hpp"
#include "../ui/sidebar.hpp"
#include "../ui/spam.hpp"

using namespace geode::prelude;

static spam::Guard toggles;

class $modify(AutoFriendsPage, FriendsProfilePage) {
    struct Fields {
        sidebar::Looks looks;
    };

    void onAutoAccept() {
        if (toggles.tooFast()) {
            FLAlertLayer::create("Slow Down!", "Flipping <cb>Autopilot</c> this fast can get you <cr>rate limited</c> by the servers!\nGive it a few seconds :3", "OK")->show();
            return;
        }

        bool enabled = !prefs::autoEnabled();
        Mod::get()->setSavedValue(prefs::saved::enabled, enabled);
        m_fields->looks.setLit(enabled);
        notify::toast(enabled ? "<cb>Autopilot</c> is <cg>on</c>!" : "<cb>Autopilot</c> is <cr>off</c>!");

        if (enabled) { auto_accept::start(); } else { auto_accept::stop(); }
    }

    bool init(UserListType type) {
        if (!FriendsProfilePage::init(type)) { return false; }
        if (prefs::logOnly()) { return true; }

        auto looks = sidebar::createLooks("autoBtn.png"_spr);
        if (!looks) { return true; }
        looks.setLit(prefs::autoEnabled());
        m_fields->looks = looks;

        sidebar::addButton(this, looks.holder, "auto-accept-button"_spr, [this](Button*) {
            this->onAutoAccept();
        });

        return true;
    }
};
