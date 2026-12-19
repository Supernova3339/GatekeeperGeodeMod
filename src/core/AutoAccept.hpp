#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/async.hpp>
#include <fryy_55.amber/classes/QuickNotification.hpp>

#include <vector>

#include "../data/history.hpp"
#include "api.hpp"

class AutoAccept final : public UserInfoDelegate, public FriendRequestDelegate {
public:
    struct Request {
        int requestID;
        history::Entry who;
        bool deny = false;
    };

    static AutoAccept* get();

    bool isRunning() const;
    bool isCalling() const;
    void start();
    void stop();

    void getUserInfoFinished(GJUserScore* score) override;
    void getUserInfoFailed(int id) override;
    void userInfoChanged(GJUserScore*) override;

    void setupPageInfo(std::string info, char const*) override;
    void loadFRequestsFinished(cocos2d::CCArray* scores, char const*) override;
    void loadFRequestsFailed(char const*, GJErrorCode code) override;
    void forceReloadRequests(bool) override;

private:
    enum class Step { Idle, Fetch, Accept };

    std::vector<Request> m_pending;
    Step m_step = Step::Idle;
    int m_total = 0;
    int m_page = 0;
    int m_seen = 0;
    size_t m_sent = 0;
    bool m_asked = false;
    int m_accepted = 0;
    int m_denied = 0;
    bool m_running = false;
    bool m_calling = false;
    // use amber as we don't need a queue for notifications
    geode::Ref<amber::QuickNotification> m_progress;
    geode::async::TaskHolder<> m_timer;
    geode::async::TaskHolder<> m_poll;
    geode::async::TaskHolder<std::vector<Request>> m_judge;

    AutoAccept();

    void armPoll();
    void next(Step step, float delay);
    void run();
    void fetchPage();
    void showProgress();
    void finish();
    void answered(api::Answer answer);
    void advance(float delay);
    void handleNext();
};
