#pragma once

#include <Geode/Geode.hpp>

namespace delay {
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
