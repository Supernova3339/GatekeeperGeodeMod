#include <Geode/modify/ProfilePage.hpp>

#include "../core/accept.hpp"

using namespace geode::prelude;

class $modify(AutoProfilePage, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        if (!m_ownProfile || !auto_accept::takeProfileStale()) { return; }
        this->onUpdate(nullptr);
    }
};
