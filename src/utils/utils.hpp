#pragma once

#include <Geode/Geode.hpp>
#include <asp/time/Instant.hpp>

#include <deque>

namespace gatekeeper::utils {
class SpamGuard {
    static constexpr size_t maxHits = 3;

    std::deque<asp::time::Instant> m_hits;

public:
    bool tooFast();
};

class Timer {
public:
    Timer() = default;
    ~Timer();

    Timer(Timer const&) = delete;
    Timer& operator=(Timer const&) = delete;

    void after(float seconds, geode::Function<void()> done);
    void cancel();

private:
    geode::Ref<cocos2d::CCNode> m_node;
};
}
