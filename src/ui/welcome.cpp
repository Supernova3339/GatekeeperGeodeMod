#include "ui.hpp"

#include "../core/AutoAccept.hpp"
#include "../data/prefs.hpp"

using namespace geode::prelude;

namespace gatekeeper::ui {

static bool asked = false;

// if we have no requests, it is safe to skip the welcome pop-up!
class Counter final : public UserInfoDelegate {
public:
    void ask(Function<void(int)> done);

    void getUserInfoFinished(GJUserScore* score) override;
    void getUserInfoFailed(int id) override;
    void userInfoChanged(GJUserScore*) override;

private:
    Function<void(int)> m_done;

    void detach();
};

struct Pal {
    int accountID;
    char const* title;
    char const* pending;
    char const* none;
};

static constexpr Pal pals[] = {
    {
        1941705,
        "Hi Ery!",
        "How's your day going? :3\n\nThis is the first-run pop-up!\n"
        "You somehow have <cr>pending requests</c>, so the real pop-up is up next!\n\n"
        "<cr>Y</c><co>o</c><cy>u</c><cg>r</c> <cj>a</c><cb>w</c><ca>e</c><cr>s</c><co>o</c><cy>m</c><cg>e</c><cj>,</c> <cb>b</c><ca>y</c> <cr>t</c><co>h</c><cy>e</c> <cg>w</c><cj>a</c><cb>y</c><ca>!</c>",
        "How's your day going? :3\n\nThis is the first-run pop-up!\n"
        "If a <cl>user</c> has <cr>pending requests</c>, they'll see a different one. You don't have any <cr>pending</c> right now, so you just get this little message :)\n\n"
        "<cr>Y</c><co>o</c><cy>u</c><cg>r</c> <cj>a</c><cb>w</c><ca>e</c><cr>s</c><co>o</c><cy>m</c><cg>e</c><cj>,</c> <cb>b</c><ca>y</c> <cr>t</c><co>h</c><cy>e</c> <cg>w</c><cj>a</c><cb>y</c><ca>!</c>",
    },
    {
        13351341,
        "Hi undefined0!",
        "Thank you for <cg>GDImageBrowser</c>, it helped a lot with the icons in here :3\n\n"
        "You've got <cr>pending requests</c>, so the real first-run pop-up is up next!",
        "Thank you for <cg>GDImageBrowser</c>, it helped a lot with the icons in here :3\n\n"
        "You don't have any <cr>pending requests</c>, so that's all for the first-run pop-up!",
    },
};

static Pal const* palFor(int accountID) {
    for (auto const& pal : pals) {
        if (pal.accountID == accountID) { return &pal; }
    }
    return nullptr;
}

static void warn() {
    createQuickPopup(
        "Hold Up!",
        "<cb>Gatekeeper</c> would <cr>accept every request</c> waiting for you right now!\n"
        "<cg>Process</c> lets it, <cy>Skip</c> pauses <cb>Auto</c> so you can set things up first. Turn it back on from your friends list :3",
        "Skip", "Process",
        420.f,
        [](FLAlertLayer*, bool process) {
            Mod::get()->setSavedValue(prefs::saved::welcomed, true);

            if (process) {
                AutoAccept::get()->start();
                return;
            }

            Mod::get()->setSavedValue(prefs::saved::enabled, false);
            ui::showToast("The current pending queue was <cr>skipped</c>, this can only happen once so please configure mod settings before closing the game!", NotificationIcon::None, 2.f);
        }
    );
}

static void hello(Pal const& pal, bool pending) {
    createQuickPopup(
        pal.title,
        pending ? pal.pending : pal.none,
        "OK", nullptr,
        420.f,
        [pending](FLAlertLayer*, bool) {
            if (pending) {
                warn();
                return;
            }
            Mod::get()->setSavedValue(prefs::saved::welcomed, true);
        }
    );
}

void showWelcome() {
    if (asked || prefs::welcomed() || prefs::logOnly()) { return; }
    if (GJAccountManager::get()->m_accountID <= 0) { return; }
    asked = true;

    static auto counter = new Counter();
    counter->ask([](int pending) {
        if (pending < 0) {
            asked = false;
            return;
        }

        auto pal = palFor(GJAccountManager::get()->m_accountID);
        if (pal) {
            hello(*pal, pending > 0);
            return;
        }

        if (pending > 0) {
            warn();
            return;
        }
        // if user has no requests, mark pop-up as shown
        Mod::get()->setSavedValue(prefs::saved::welcomed, true);
    });
}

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

}
