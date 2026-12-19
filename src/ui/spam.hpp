#pragma once

#include <asp/time/Instant.hpp>

#include <deque>

namespace spam {
class Guard {
    static constexpr size_t maxHits = 3;

    std::deque<asp::time::Instant> m_hits;

public:
    // true if this press is too soon after the last few, otherwise counts it
    bool tooFast();
};
}
