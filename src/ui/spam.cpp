#include "spam.hpp"

using asp::time::Duration;
using asp::time::Instant;

bool spam::Guard::tooFast() {
    auto window = Duration::fromSecs(5);
    while (!m_hits.empty() && m_hits.front().elapsed() > window) { m_hits.pop_front(); }
    if (m_hits.size() >= maxHits) { return true; }

    m_hits.push_back(Instant::now());
    return false;
}
