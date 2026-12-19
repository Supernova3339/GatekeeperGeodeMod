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

enum class Outcome { Empty, Hit, Miss };

struct Cache {
    Patterns patterns;
    std::vector<std::string> sources;
};

enum class Verdict { Accept, Skip, Deny };

struct Decision {
    Verdict verdict;
    std::string reason;
    bool regex = false;
};

// everything judge needs, copied on the main thread so the regex work can run elsewhere
struct Rules {
    bool enabled = false;
    std::vector<std::string> skip;
    std::vector<std::string> accept;
    std::vector<std::string> deny;
    std::string acceptMiss;
    std::string noMessage;
    std::string withMessage;
};

[[nodiscard]] Rules snapshot();

// safe off the main thread, only touches what it's given
[[nodiscard]] Decision judge(Rules const& rules, std::string const& name, std::string const& message);
}
