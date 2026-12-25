#pragma once

#include <Geode/Geode.hpp>

namespace gatekeeper::api {
struct Question {
    int accountID;
    int requestID;
    std::string username;
    std::string message;
};

enum class Answer { Yes, No, Unknown };

[[nodiscard]] bool enabled();

void ask(Question question, geode::Function<void(Answer)> done);

void reset();
}
