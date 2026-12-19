#pragma once

#include <asp/time/Instant.hpp>

#include <deque>

namespace spam {
class Guard {
    static constexpr size_t maxHits = 3;

    std::deque<asp::time::Instant> m_hits;

public:
    bool tooFast();
};
}
