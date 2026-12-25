#include "utils.hpp"

#include <utility>

using namespace geode::prelude;

bool gatekeeper::utils::SpamGuard::tooFast() {
    auto window = asp::time::Duration::fromSecs(5);
    while (!m_hits.empty() && m_hits.front().elapsed() > window) { m_hits.pop_front(); }
    if (m_hits.size() >= maxHits) { return true; }

    m_hits.push_back(asp::time::Instant::now());
    return false;
}

gatekeeper::utils::Timer::~Timer() {
    this->cancel();
}

void gatekeeper::utils::Timer::after(float seconds, Function<void()> done) {
    // cant free this while its action is still running
    if (m_node) {
        m_node->stopAllActions();
        queueInMainThread([old = std::move(m_node)] {});
    }

    m_node = CCNode::create();
    // no scene = actions dont run without this
    m_node->onEnter();
    m_node->runAction(CCSequence::create(
        CCDelayTime::create(seconds),
        CallFuncExt::create(std::move(done)),
        nullptr
    ));
}

void gatekeeper::utils::Timer::cancel() {
    if (!m_node) { return; }

    m_node->stopAllActions();
    m_node = nullptr;
}
