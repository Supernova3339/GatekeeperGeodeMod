#include "filter.hpp"

#include <Geode/Geode.hpp>

#include <algorithm>

#include "../data/prefs.hpp"
#include "../settings/settings.hpp"

using namespace geode::prelude;

namespace gatekeeper {

constexpr auto flags = std::regex::ECMAScript | std::regex::icase;
// set max length to reduce hanging when processing regex
constexpr size_t maxInput = 500;

using filter::Cache;
using filter::Outcome;

static std::vector<std::string> sourcesOf(char const* key) {
    auto setting = geode::cast::typeinfo_pointer_cast<RegexSetting>(Mod::get()->getSetting(key));
    if (!setting) { return {}; }
    return setting->getValue();
}

static Outcome check(std::vector<std::string> const& sources, Cache& cache, std::string const& name, std::string const& message, std::string& hit) {
    if (sources.empty()) { return Outcome::Empty; }

    if (sources != cache.sources) {
        cache.sources = sources;
        cache.patterns.set(sources);
    }

    auto found = cache.patterns.find(name);
    if (!found) { found = cache.patterns.find(message); }
    if (!found) { return Outcome::Miss; }

    hit = *found;
    return Outcome::Hit;
}

// ignore color tags from regex
static std::string quoted(std::string text) {
    std::erase(text, '<');
    return fmt::format("<cy>{}</c>", text);
}

std::optional<std::string> filter::problem(std::string const& source) {
    try {
        [[maybe_unused]] std::regex regex(source, flags);
    } catch (std::regex_error const& e) {
        return e.what();
    }
    return std::nullopt;
}

bool filter::matches(std::string const& source, std::string const& text) {
    try {
        return std::regex_search(text, std::regex(source, flags));
    } catch (std::regex_error const&) {
        return false;
    }
}

void filter::Patterns::set(std::vector<std::string> const& sources) {
    m_regexes.clear();
    m_sources.clear();
    for (auto const& source : sources) {
        if (source.empty()) { continue; }

        try {
            m_regexes.emplace_back(source, flags);
            m_sources.push_back(source);
        } catch (std::regex_error const&) {}
    }
}

std::optional<std::string> filter::Patterns::find(std::string const& text) const {
    auto end = text.begin() + static_cast<std::ptrdiff_t>(std::min(text.size(), maxInput));
    for (size_t i = 0; i < m_regexes.size(); i++) {
        // std::regex can also give up on long input with a stack error, this makes sure that will not happen
        try {
            if (std::regex_search(text.begin(), end, m_regexes[i])) { return m_sources[i]; }
        } catch (std::regex_error const&) {}
    }
    return std::nullopt;
}

filter::Rules filter::snapshot() {
    return {
        .enabled = prefs::get<"filters-enabled", bool>(),
        .skip = sourcesOf("skip-patterns"),
        .accept = sourcesOf("accept-patterns"),
        .deny = sourcesOf("deny-patterns"),
        .acceptMiss = prefs::get<"accept-miss", std::string>(),
        .noMessage = prefs::get<"no-message", std::string>(),
        .withMessage = prefs::get<"with-message", std::string>(),
    };
}

filter::Decision filter::judge(Rules const& rules, std::string const& name, std::string const& message) {
    static Cache skip;
    static Cache accept;
    static Cache deny;

    if (rules.enabled) {
        std::string hit;
        if (check(rules.skip, skip, name, message, hit) == Outcome::Hit) { return { Verdict::Skip, "" }; }
        if (check(rules.deny, deny, name, message, hit) == Outcome::Hit) {
            return { Verdict::Deny, fmt::format("It matched your <cr>deny</c> list: {}", quoted(hit)), true };
        }

        switch (check(rules.accept, accept, name, message, hit)) {
            case Outcome::Hit: return { Verdict::Accept, fmt::format("It matched your <cg>accept</c> list: {}", quoted(hit)), true };
            case Outcome::Miss: {
                bool denyMiss = rules.acceptMiss == "Deny";
                return {
                    denyMiss ? Verdict::Deny : Verdict::Skip,
                    denyMiss ? "It didn't match your <cg>accept</c> list, and you told it to <cr>deny</c> those." : "",
                    denyMiss
                };
            }
            case Outcome::Empty: break;
        }
    }

    bool empty = message.empty();
    auto const& mode = empty ? rules.noMessage : rules.withMessage;
    auto which = empty ? "without a message" : "with a message";
    if (mode == "Skip") { return { Verdict::Skip, "" }; }
    if (mode == "Deny") { return { Verdict::Deny, fmt::format("Your settings deny requests <cy>{}</c>.", which) }; }
    return { Verdict::Accept, fmt::format("Your settings accept requests <cy>{}</c>.", which) };
}

}
