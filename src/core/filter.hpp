#pragma once

#include <optional>
#include <regex>
#include <string>
#include <vector>

namespace filter {
[[nodiscard]] std::optional<std::string> problem(std::string const& source);

[[nodiscard]] bool matches(std::string const& source, std::string const& text);

class Patterns {
    std::vector<std::regex> m_regexes;
    std::vector<std::string> m_sources;

public:
    void set(std::vector<std::string> const& sources);
    [[nodiscard]] std::optional<std::string> find(std::string const& text) const;
};

enum class Verdict { Accept, Skip, Deny };

struct Decision {
    Verdict verdict;
    std::string reason;
    bool regex = false;
};

[[nodiscard]] Decision judge(std::string const& name, std::string const& message);
}
