#pragma once

#include <Geode/Geode.hpp>
#include <asp/time/Instant.hpp>

#include <deque>

namespace spam {
using asp::time::Duration;
using asp::time::Instant;

class Guard {
    static constexpr size_t maxHits = 3;

    std::deque<Instant> m_hits;

public:
    // true if this press is too soon after the last few, otherwise counts it
    bool tooFast() {
        auto window = Duration::fromSecs(5);
        while (!m_hits.empty() && m_hits.front().elapsed() > window) { m_hits.pop_front(); }
        if (m_hits.size() >= maxHits) { return true; }

        m_hits.push_back(Instant::now());
        return false;
    }
};
}
