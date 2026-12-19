#include "Counter.hpp"

using namespace geode::prelude;

void Counter::ask(Function<void(int)> done) {
    m_done = std::move(done);

    auto glm = GameLevelManager::get();
    glm->m_userInfoDelegate = this;
    glm->getGJUserInfo(GJAccountManager::get()->m_accountID);
}

void Counter::detach() {
    auto glm = GameLevelManager::get();
    if (glm->m_userInfoDelegate == this) { glm->m_userInfoDelegate = nullptr; }
}

void Counter::getUserInfoFinished(GJUserScore* score) {
    if (score->m_accountID != GJAccountManager::get()->m_accountID) { return; }
    this->detach();

    if (auto done = std::move(m_done)) { done(score->m_friendReqCount); }
}

void Counter::getUserInfoFailed(int) {
    this->detach();

    if (auto done = std::move(m_done)) { done(-1); }
}

void Counter::userInfoChanged(GJUserScore*) {}
