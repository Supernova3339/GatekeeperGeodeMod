#include "accept.hpp"

#include <utility>

#include "AutoAccept.hpp"

using namespace geode::prelude;

static bool profileStale = false;
static bool inboxStale = false;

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
