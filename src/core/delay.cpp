#include "delay.hpp"

#include <utility>

using namespace geode::prelude;

delay::Timer::~Timer() {
    this->cancel();
}

void delay::Timer::after(float seconds, Function<void()> done) {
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

void delay::Timer::cancel() {
    if (!m_node) { return; }

    m_node->stopAllActions();
    m_node = nullptr;
}
