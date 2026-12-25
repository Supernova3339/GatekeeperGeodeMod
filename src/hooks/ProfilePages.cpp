#include <Geode/modify/FriendsProfilePage.hpp>
#include <Geode/modify/ProfilePage.hpp>

#include "../core/AutoAccept.hpp"
#include "../data/prefs.hpp"
#include "../ui/ui.hpp"
#include "../utils/utils.hpp"

using namespace geode::prelude;
using namespace gatekeeper;

class $modify(AutoProfilePage, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        if (!m_ownProfile || !AutoAccept::takeProfileStale()) { return; }
        this->onUpdate(nullptr);
    }
};

static gatekeeper::utils::SpamGuard toggles;

class $modify(AutoFriendsPage, FriendsProfilePage) {
    struct Fields {
        ui::SidebarLooks looks;
    };

    void onAutoAccept() {
        if (toggles.tooFast()) {
            FLAlertLayer::create("Slow Down!", "Flipping <cb>Autopilot</c> this fast can get you <cr>rate limited</c> by the servers!\nGive it a few seconds :3", "OK")->show();
            return;
        }

        bool enabled = !prefs::autoEnabled();
        Mod::get()->setSavedValue(prefs::saved::enabled, enabled);
        m_fields->looks.setLit(enabled);
        ui::showToast(enabled ? "<cb>Autopilot</c> is <cg>on</c>!" : "<cb>Autopilot</c> is <cr>off</c>!");

        if (enabled) { AutoAccept::get()->start(); } else { AutoAccept::get()->stop(); }
    }

    bool init(UserListType type) {
        if (!FriendsProfilePage::init(type)) { return false; }
        if (prefs::logOnly()) { return true; }

        auto looks = ui::SidebarLooks::fromFrame("autoBtn.png"_spr);
        if (!looks) { return true; }
        looks.setLit(prefs::autoEnabled());
        m_fields->looks = looks;

        ui::addSidebarButton(this, looks.holder, "auto-accept-button"_spr, [this](Button*) {
            this->onAutoAccept();
        });

        return true;
    }
};
