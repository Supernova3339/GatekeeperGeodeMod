#pragma once

#include <string>

namespace auto_accept {
void init();

void start();

void stop();

[[nodiscard]] bool isRunning();

[[nodiscard]] bool isCalling();

// this is a disgusting hack from yours truly :3
void markStale();

[[nodiscard]] bool takeProfileStale();

[[nodiscard]] bool takeInboxStale();

[[nodiscard]] int totalFromPageInfo(std::string const& info, int fallback);
}
