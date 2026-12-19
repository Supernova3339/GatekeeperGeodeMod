#include "accept.hpp"

#include <fryy_55.amber/classes/QuickNotification.hpp>

#include <algorithm>
#include <ctime>
#include <utility>

#include "../data/history.hpp"
#include "../data/prefs.hpp"
#include "api.hpp"
#include "filter.hpp"

using namespace geode::prelude;
using history::Entry;

static bool profileStale = false;
static bool inboxStale = false;

// 2.5s between requests so we don't get ratelimited - thanks dankmeme!
constexpr float requestDelay = 2.5f;
constexpr float firstDelay = 0.6f;
constexpr int pageSize = 10;
constexpr int64_t minPollMinutes = 5;

struct Request {
    int requestID;
    Entry who;
    bool deny = false;
};

class AutoAccept final : public CCObject, public UserInfoDelegate, public FriendRequestDelegate {
    enum class Step { Idle, Fetch, Accept };

    std::vector<Request> m_pending;
    Step m_step = Step::Idle;
    float m_wait = 0.f;
    int m_total = 0;
    int m_page = 0;
    int m_seen = 0;
    size_t m_sent = 0;
    bool m_asked = false;
    int m_accepted = 0;
    int m_denied = 0;
    bool m_running = false;
    bool m_calling = false;
    float m_pollWait = 0.f;
    // use amber as we don't need a queue for notifications
    Ref<amber::QuickNotification> m_progress;

    static float pollSeconds() {
        return static_cast<float>(std::max(prefs::pollMinutes().value_or(minPollMinutes), minPollMinutes)) * 60.f;
    }

    AutoAccept() {
        m_pollWait = pollSeconds();

        // one timer for everything
        CCDirector::get()->getScheduler()->scheduleSelector(schedule_selector(AutoAccept::tick), this, 0.f, kCCRepeatForever, 0.f, false);
    }

    void next(Step step, float delay) {
        m_step = step;
        m_wait = delay;
    }

    void fetchPage() {
        auto glm = GameLevelManager::get();
        glm->m_friendRequestDelegate = this;
        glm->getFriendRequests(false, m_page, 0, "", false);
    }

    void showProgress() {
        if (!prefs::get<"show-notification", bool>()) { return; }

        // I am a comedian
        auto text = fmt::format("Gatekeeping... <cy>{}/{}</c>", m_sent, m_pending.size());
        if (m_progress) {
            m_progress->setString(text);
            return;
        }

        m_progress = amber::QuickNotification::create(text, NotificationIcon::Loading, 0.f);
        if (m_progress) { m_progress->show(); }
    }

    void finish() {
        prefs::trace("accepted {} and denied {} of {} friend requests", m_accepted, m_denied, m_pending.size());

        int accepted = m_accepted;
        int handled = m_accepted + m_denied;

        auto notification = m_progress;
        m_progress = nullptr;
        stop();

        if (accepted > 0) { GameLevelManager::get()->resetStoredUserList(UserListType::Friends); }

        if (!notification) { return; }
        if (handled <= 0) {
            notification->cancel();
            return;
        }

        notification->setString(fmt::format("Handled <cg>{}</c> friend {}!", handled, handled == 1 ? "request" : "requests"));
        notification->setIcon(NotificationIcon::Success);
        notification->setTime(1.5f);
    }

    void answered(api::Answer answer) {
        if (!m_running) { return; }
        if (answer == api::Answer::Yes) {
            auto& who = m_pending[m_sent].who;
            who.api = true;
            who.reason = "Your <cy>API</c> said <cg>yes</c>.\n" + who.reason;
            next(Step::Accept, 0.f);
            return;
        }

        if (answer == api::Answer::No && prefs::get<"api-deny", bool>()) {
            m_pending[m_sent].deny = true;
            m_pending[m_sent].who.api = true;
            m_pending[m_sent].who.reason = "Your <cy>API</c> said <cr>no</c>, and you told it to deny those.";
            next(Step::Accept, 0.f);
            return;
        }

        prefs::trace("the api didn't say yes to account {}, leaving it in your requests", m_pending[m_sent].who.accountID);
        advance(0.f);
    }

    void advance(float delay) {
        m_asked = false;
        m_sent++;
        showProgress();

        if (m_sent >= m_pending.size()) {
            finish();
            return;
        }
        next(Step::Accept, delay);
    }

    void handleNext() {
        auto const& request = m_pending[m_sent];

        if (!request.deny && !m_asked && api::enabled()) {
            m_asked = true;
            m_step = Step::Idle;
            api::ask({
                .accountID = request.who.accountID,
                .requestID = request.requestID,
                .username = request.who.name,
                .message = request.who.message,
            }, [this](api::Answer answer) { this->answered(answer); });
            return;
        }

        auto accountID = request.who.accountID;
        auto requestID = request.requestID;
        prefs::trace("{} request {} from account {} ({}/{})", request.deny ? "denying" : "accepting", requestID, accountID, m_sent + 1, m_pending.size());

        auto glm = GameLevelManager::get();
        m_calling = true;
        bool sent = request.deny ? glm->deleteFriendRequests(accountID, nullptr, false) : glm->acceptFriendRequest(accountID, requestID);
        m_calling = false;
        if (sent) {
            (request.deny ? m_denied : m_accepted)++;
            auto entry = request.who;
            entry.time = static_cast<int64_t>(std::time(nullptr));
            entry.denied = request.deny;
            history::add(std::move(entry));
            auto_accept::markStale();
        }

        advance(requestDelay);
    }

    void tick(float dt) {
        poll(dt);
        step(dt);
    }

    void poll(float dt) {
        m_pollWait = std::min(m_pollWait - dt, pollSeconds());
        if (m_pollWait > 0.f) { return; }

        m_pollWait = pollSeconds();
        if (!prefs::pollMinutes() || !prefs::automatic()) { return; }

        prefs::trace("checking for new friend requests");
        start();
    }

    void step(float dt) {
        if (m_step == Step::Idle) { return; }

        if (GJAccountManager::get()->m_accountID <= 0 || prefs::logOnly()) {
            stop();
            return;
        }

        m_wait -= dt;
        if (m_wait > 0.f) { return; }

        if (m_step == Step::Fetch) {
            m_step = Step::Idle;
            fetchPage();
            return;
        }

        handleNext();
    }

public:
    static AutoAccept* get() {
        static auto instance = new AutoAccept();
        return instance;
    }

    bool isRunning() const { return m_running; }
    bool isCalling() const { return m_calling; }

    void start() {
        int accountID = GJAccountManager::get()->m_accountID;
        if (accountID <= 0 || m_running) { return; }
        m_running = true;

        auto glm = GameLevelManager::get();
        glm->m_userInfoDelegate = this;
        glm->getGJUserInfo(accountID);
    }

    void stop() {
        auto glm = GameLevelManager::get();
        if (glm->m_userInfoDelegate == this) { glm->m_userInfoDelegate = nullptr; }
        if (glm->m_friendRequestDelegate == this) { glm->m_friendRequestDelegate = nullptr; }

        if (m_progress) {
            m_progress->cancel();
            m_progress = nullptr;
        }

        m_pending.clear();
        m_step = Step::Idle;
        m_total = 0;
        m_page = 0;
        m_seen = 0;
        m_sent = 0;
        m_asked = false;
        m_accepted = 0;
        m_denied = 0;
        api::reset();
        m_running = false;
    }

    void getUserInfoFinished(GJUserScore* score) override {
        // other mods and the game ask for user info too, we only care about ourselves #selfish
        if (score->m_accountID != GJAccountManager::get()->m_accountID) { return; }

        auto glm = GameLevelManager::get();
        if (glm->m_userInfoDelegate == this) { glm->m_userInfoDelegate = nullptr; }

        prefs::trace("we have {} friend requests", score->m_friendReqCount);
        if (score->m_friendReqCount <= 0) {
            stop();
            return;
        }

        fetchPage();
    }

    void getUserInfoFailed(int id) override {
        log::warn("oopsie, couldn't get info for account {}", id);
        stop();
    }

    void userInfoChanged(GJUserScore*) override {}

    void setupPageInfo(std::string info, char const*) override {
        m_total = auto_accept::totalFromPageInfo(info, 0);
    }

    void loadFRequestsFinished(CCArray* scores, char const*) override {
        auto glm = GameLevelManager::get();
        for (auto score : CCArrayExt<GJUserScore*>(scores)) {
            m_seen++;

            auto request = glm->friendRequestFromAccountID(score->m_accountID);
            if (!request) { continue; }

            auto handled = std::ranges::any_of(m_pending, [&](Request const& other) { return other.who.accountID == score->m_accountID; });
            if (handled) { continue; }

            auto decision = filter::judge(score->m_userName, request->m_message);
            if (decision.verdict == filter::Verdict::Skip) {
                prefs::trace("skipping request {} from account {}, your settings say so", request->m_requestID, score->m_accountID);
                continue;
            }

            Entry who {
                .name = score->m_userName,
                .hadMessage = !request->m_message.empty(),
                .message = request->m_message,
                .accountID = score->m_accountID,
                .regex = decision.regex,
                .reason = std::move(decision.reason),
            };
            who.setLook(score);
            m_pending.push_back({ request->m_requestID, std::move(who), decision.verdict == filter::Verdict::Deny });
        }

        // accepting while paging shuffles the pages, so look at all of them first
        if (scores->count() >= pageSize && m_seen < m_total) {
            m_page++;
            next(Step::Fetch, requestDelay);
            return;
        }

        prefs::trace("found {} requests to handle, going {} seconds apart", m_pending.size(), requestDelay);

        if (m_pending.empty()) {
            stop();
            return;
        }

        showProgress();
        next(Step::Accept, firstDelay);
    }

    void loadFRequestsFailed(char const*, GJErrorCode code) override {
        log::warn("oopsie, couldn't load friend requests ({})", static_cast<int>(code));
        stop();
    }

    void forceReloadRequests(bool) override {}
};

void auto_accept::init() { AutoAccept::get(); }
void auto_accept::start() { AutoAccept::get()->start(); }
void auto_accept::stop() { AutoAccept::get()->stop(); }
bool auto_accept::isRunning() { return AutoAccept::get()->isRunning(); }
bool auto_accept::isCalling() { return AutoAccept::get()->isCalling(); }

void auto_accept::markStale() {
    profileStale = true;
    inboxStale = true;
}

bool auto_accept::takeProfileStale() { return std::exchange(profileStale, false); }
bool auto_accept::takeInboxStale() { return std::exchange(inboxStale, false); }

int auto_accept::totalFromPageInfo(std::string const& info, int fallback) {
    return numFromString<int>(info.substr(0, info.find(':'))).unwrapOr(fallback);
}
