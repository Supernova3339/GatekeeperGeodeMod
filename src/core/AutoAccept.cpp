#include "AutoAccept.hpp"

#include <algorithm>
#include <ctime>
#include <thread>
#include <utility>

#include "../data/prefs.hpp"
#include "filter.hpp"

using namespace geode::prelude;

namespace gatekeeper {

using history::Entry;

// 2.5s between requests so we don't get ratelimited - thanks dankmeme!
constexpr float requestDelay = 2.5f;
constexpr float firstDelay = 0.6f;
constexpr int pageSize = 10;
constexpr int64_t minPollMinutes = 5;

static std::vector<AutoAccept::Request> judgeAll(filter::Rules const& rules, std::vector<AutoAccept::Request> found) {
    std::vector<AutoAccept::Request> kept;
    for (auto& request : found) {
        auto decision = filter::judge(rules, request.who.name, request.who.message);
        if (decision.verdict == filter::Verdict::Skip) { continue; }

        request.who.regex = decision.regex;
        request.who.reason = std::move(decision.reason);
        request.deny = decision.verdict == filter::Verdict::Deny;
        kept.push_back(std::move(request));
    }
    return kept;
}

static float pollSeconds() {
    return static_cast<float>(std::max(prefs::pollMinutes().value_or(minPollMinutes), minPollMinutes)) * 60.f;
}

AutoAccept* AutoAccept::get() {
    static auto instance = new AutoAccept();
    return instance;
}

AutoAccept::AutoAccept() {
    this->armPoll();
}

bool AutoAccept::isRunning() const { return m_running; }
bool AutoAccept::isCalling() const { return m_calling; }

void AutoAccept::armPoll() {
    m_poll.after(pollSeconds(), [this] {
        this->armPoll();
        if (!prefs::pollMinutes() || !prefs::automatic()) { return; }

        prefs::trace("checking for new friend requests");
        this->start();
    });
}

void AutoAccept::next(Step step, float wait) {
    m_step = step;
    m_timer.after(wait, [this] { this->run(); });
}

void AutoAccept::run() {
    if (m_step == Step::Idle) { return; }

    if (GJAccountManager::get()->m_accountID <= 0 || prefs::logOnly()) {
        this->stop();
        return;
    }

    if (m_step == Step::Fetch) {
        m_step = Step::Idle;
        this->fetchPage();
        return;
    }

    this->handleNext();
}

void AutoAccept::fetchPage() {
    auto glm = GameLevelManager::get();
    glm->m_friendRequestDelegate = this;
    glm->getFriendRequests(false, m_page, 0, "", false);
}

void AutoAccept::showProgress() {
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

void AutoAccept::finish() {
    prefs::trace("accepted {} and denied {} of {} friend requests", m_accepted, m_denied, m_pending.size());

    int accepted = m_accepted;
    int handled = m_accepted + m_denied;

    auto notification = m_progress;
    m_progress = nullptr;
    this->stop();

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

void AutoAccept::answered(api::Answer answer) {
    if (!m_running) { return; }
    if (answer == api::Answer::Yes) {
        auto& who = m_pending[m_sent].who;
        who.api = true;
        who.reason = "Your <cy>API</c> said <cg>yes</c>.\n" + who.reason;
        this->next(Step::Accept, 0.f);
        return;
    }

    if (answer == api::Answer::No && prefs::get<"api-deny", bool>()) {
        m_pending[m_sent].deny = true;
        m_pending[m_sent].who.api = true;
        m_pending[m_sent].who.reason = "Your <cy>API</c> said <cr>no</c>, and you told it to deny those.";
        this->next(Step::Accept, 0.f);
        return;
    }

    prefs::trace("the api didn't say yes to account {}, leaving it in your requests", m_pending[m_sent].who.accountID);
    this->advance(0.f);
}

void AutoAccept::advance(float delay) {
    m_asked = false;
    m_sent++;
    this->showProgress();

    if (m_sent >= m_pending.size()) {
        this->finish();
        return;
    }
    this->next(Step::Accept, delay);
}

void AutoAccept::handleNext() {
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
        AutoAccept::markStale();
    }

    this->advance(requestDelay);
}

void AutoAccept::start() {
    int accountID = GJAccountManager::get()->m_accountID;
    if (accountID <= 0 || m_running) { return; }
    m_running = true;

    auto glm = GameLevelManager::get();
    glm->m_userInfoDelegate = this;
    glm->getGJUserInfo(accountID);
}

void AutoAccept::stop() {
    auto glm = GameLevelManager::get();
    if (glm->m_userInfoDelegate == this) { glm->m_userInfoDelegate = nullptr; }
    if (glm->m_friendRequestDelegate == this) { glm->m_friendRequestDelegate = nullptr; }

    if (m_progress) {
        m_progress->cancel();
        m_progress = nullptr;
    }

    m_timer.cancel();
    m_batch++;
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

void AutoAccept::getUserInfoFinished(GJUserScore* score) {
    // other mods and the game ask for user info too, we only care about ourselves #selfish
    if (score->m_accountID != GJAccountManager::get()->m_accountID) { return; }

    auto glm = GameLevelManager::get();
    if (glm->m_userInfoDelegate == this) { glm->m_userInfoDelegate = nullptr; }

    prefs::trace("we have {} friend requests", score->m_friendReqCount);
    if (score->m_friendReqCount <= 0) {
        this->stop();
        return;
    }

    this->fetchPage();
}

void AutoAccept::getUserInfoFailed(int id) {
    log::warn("oopsie, couldn't get info for account {}", id);
    this->stop();
}

void AutoAccept::userInfoChanged(GJUserScore*) {}

void AutoAccept::setupPageInfo(std::string info, char const*) {
    m_total = AutoAccept::totalFromPageInfo(info, 0);
}

void AutoAccept::loadFRequestsFinished(CCArray* scores, char const*) {
    auto glm = GameLevelManager::get();
    std::vector<Request> found;
    for (auto score : CCArrayExt<GJUserScore*>(scores)) {
        m_seen++;

        auto request = glm->friendRequestFromAccountID(score->m_accountID);
        if (!request) { continue; }

        auto handled = std::ranges::any_of(m_pending, [&](Request const& other) { return other.who.accountID == score->m_accountID; });
        if (handled) { continue; }

        Entry who {
            .name = score->m_userName,
            .hadMessage = !request->m_message.empty(),
            .message = request->m_message,
            .accountID = score->m_accountID,
        };
        who.setLook(score);
        found.push_back({ request->m_requestID, std::move(who) });
    }

    // accepting while paging shuffles the pages, so look at all of them first
    bool more = scores->count() >= pageSize && m_seen < m_total;
    auto count = found.size();

    int batch = ++m_batch;
    std::thread([this, batch, count, more, rules = filter::snapshot(), found = std::move(found)]() mutable {
        auto kept = judgeAll(rules, std::move(found));
        queueInMainThread([this, batch, count, more, kept = std::move(kept)]() mutable {
            if (batch != m_batch) { return; }
            this->judged(std::move(kept), count, more);
        });
    }).detach();
}

void AutoAccept::judged(std::vector<Request> kept, size_t count, bool more) {
    prefs::trace("skipped {} requests, your settings say so", count - kept.size());
    for (auto& request : kept) { m_pending.push_back(std::move(request)); }

    if (more) {
        m_page++;
        this->next(Step::Fetch, requestDelay);
        return;
    }

    prefs::trace("found {} requests to handle, going {} seconds apart", m_pending.size(), requestDelay);

    if (m_pending.empty()) {
        this->stop();
        return;
    }

    this->showProgress();
    this->next(Step::Accept, firstDelay);
}

void AutoAccept::loadFRequestsFailed(char const*, GJErrorCode code) {
    log::warn("oopsie, couldn't load friend requests ({})", static_cast<int>(code));
    this->stop();
}

void AutoAccept::forceReloadRequests(bool) {}

static bool profileStale = false;
static bool inboxStale = false;

void AutoAccept::markStale() {
    profileStale = true;
    inboxStale = true;
}

bool AutoAccept::takeProfileStale() { return std::exchange(profileStale, false); }
bool AutoAccept::takeInboxStale() { return std::exchange(inboxStale, false); }

int AutoAccept::totalFromPageInfo(std::string const& info, int fallback) {
    return numFromString<int>(info.substr(0, info.find(':'))).unwrapOr(fallback);
}

}
