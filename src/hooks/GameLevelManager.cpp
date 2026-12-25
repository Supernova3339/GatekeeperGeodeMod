#include <Geode/modify/GameLevelManager.hpp>

#include <ctime>

#include "../core/AutoAccept.hpp"
#include "../data/history.hpp"

using namespace geode::prelude;
using namespace gatekeeper;

static void confirm(char const* what, std::string const& response, std::string const& tag, int& checked) {
    if (checked >= 3) { return; }
    checked++;

    if (response == "1") {
        log::info("server confirmed {} ({})", what, tag);
    } else {
        log::warn("server did not confirm {} ({}), it said: {}", what, tag, response);
    }
}

class $modify(AcceptCheckManager, GameLevelManager) {
    bool acceptFriendRequest(int accountID, int requestID) {
        history::Entry entry;
        if (auto request = this->friendRequestFromAccountID(accountID)) {
            entry.hadMessage = !request->m_message.empty();
            entry.message = request->m_message;
        }

        bool started = GameLevelManager::acceptFriendRequest(accountID, requestID);
        if (!started) { return started; }

        AutoAccept::markStale();
        if (AutoAccept::get()->isCalling()) { return started; }

        auto score = this->userInfoForAccountID(accountID);
        entry.name = score ? std::string(score->m_userName) : fmt::format("Account {}", accountID);
        entry.accountID = accountID;
        entry.time = static_cast<int64_t>(std::time(nullptr));
        entry.automatic = false;
        if (score) { entry.setLook(score); }
        history::add(std::move(entry));
        return started;
    }

    void onAcceptFriendRequestCompleted(std::string response, std::string tag) {
        GameLevelManager::onAcceptFriendRequestCompleted(response, tag);

        static int checked = 0;
        confirm("an accept", response, tag, checked);
    }

    void onDeleteFriendRequestCompleted(std::string response, std::string tag) {
        GameLevelManager::onDeleteFriendRequestCompleted(response, tag);

        static int checked = 0;
        confirm("a delete", response, tag, checked);
    }
};
