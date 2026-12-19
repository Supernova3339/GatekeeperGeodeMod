#include "welcome.hpp"

#include "../data/prefs.hpp"
#include "../ui/notify.hpp"
#include "Counter.hpp"
#include "accept.hpp"

using namespace geode::prelude;

static bool asked = false;

constexpr int ery = 1941705;

static void warn() {
    char const* title = "Hold Up!";
    char const* body =
        "<cb>Gatekeeper</c> would <cr>accept every request</c> waiting for you right now!\n"
        "<cg>Process</c> lets it, <cy>Skip</c> pauses <cb>Auto</c> so you can set things up first. Turn it back on from your friends list :3";

    // we love ery :3
    if (GJAccountManager::get()->m_accountID == ery) {
        title = "Hi Ery!";
        body =
            "How's your day going? :3\n\nThis is the first-run pop-up!\n"
            "If a <cl>user</c> has <cr>pending requests</c>, they'll see this. Else, they won't! You don't have any <cr>pending</c> right now, so I switched this up to give you a little message :)\n\n"
            "<cr>Y</c><co>o</c><cy>u</c><cg>r</c> <cj>a</c><cb>w</c><ca>e</c><cr>s</c><co>o</c><cy>m</c><cg>e</c><cj>,</c> <cb>b</c><ca>y</c> <cr>t</c><co>h</c><cy>e</c> <cg>w</c><cj>a</c><cb>y</c><ca>!</c>";
    }

    createQuickPopup(
        title,
        body,
        "Skip", "Process",
        420.f,
        [](FLAlertLayer*, bool process) {
            Mod::get()->setSavedValue(prefs::saved::welcomed, true);

            if (process) {
                auto_accept::start();
                return;
            }

            Mod::get()->setSavedValue(prefs::saved::enabled, false);
            notify::toast("The currennt pending queue was <cr>skipped</c>, this can only happen once so please configure mod settings before closing the game!", NotificationIcon::None, 2.f);
        }
    );
}

void welcome::maybeShow() {
    if (asked || prefs::welcomed() || prefs::logOnly()) { return; }
    if (GJAccountManager::get()->m_accountID <= 0) { return; }
    asked = true;

    if (GJAccountManager::get()->m_accountID == ery) {
        warn();
        return;
    }

    static auto counter = new Counter();
    counter->ask([](int pending) {
        if (pending < 0) {
            asked = false;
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
