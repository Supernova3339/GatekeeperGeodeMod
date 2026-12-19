#pragma once

#include <Geode/Geode.hpp>

// if we have no requests, it is safe to skip the welcome pop-up!
class Counter final : public UserInfoDelegate {
public:
    void ask(geode::Function<void(int)> done);

    void getUserInfoFinished(GJUserScore* score) override;
    void getUserInfoFailed(int id) override;
    void userInfoChanged(GJUserScore*) override;

private:
    geode::Function<void(int)> m_done;

    void detach();
};
