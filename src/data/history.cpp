#include "history.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <unordered_map>

#include "prefs.hpp"

using namespace geode::prelude;

namespace gatekeeper {

using history::Entry;

constexpr size_t maxEntries = 100;
constexpr int64_t duplicateSeconds = 120;

static bool sameRequest(Entry const& a, Entry const& b) {
    return a.accountID > 0 && a.accountID == b.accountID && a.denied == b.denied
        && std::abs(a.time - b.time) < duplicateSeconds;
}

static std::vector<Entry> examples() {
    // made up entries based off mod devs - i ran out
    std::pair<char const*, int> people[] = {
        { "Bonneville1", 4882817 }, { "arcticwoof", 7689052 }, { "raydeeux", 1941705 }, { "Fryy55", 13369735 },
        { "Nwo5", 25635884 }, { "Dankmeme01", 9735891 }, { "cheeseworks", 6408873 }, { "cvolton", 761691 },
        { "OwO", 0 }, { "UwU", 0 }, { "EwE", 0 }, { "Rawr", 0 },
        { "Nyaa", 0 }, { "Carrots", 0 }, { "slideglide", 26979350 }, { "catxus", 14467409 },
        { "thesillydoggo", 16778880 }, { "alphalaneous", 1139015 }, { "I ran", 0 }, { "out", 0 },
        { "of", 0 }, { "username", 0 }, { "ideas", 0 }, { "sorry", 0 },
    };

    auto now = static_cast<int64_t>(std::time(nullptr));
    std::vector<Entry> out;
    int i = 0;
    for (auto const& [name, accountID] : people) {
        bool message = i % 3 == 0;
        Entry entry;
        entry.name = name;
        entry.accountID = accountID;
        entry.hadMessage = message;
        if (message) { entry.message = "hi!! i love your levels, add me back :3"; }
        entry.time = now - 40 - i * 37 * 60;
        entry.automatic = i % 4 != 1;
        entry.denied = !entry.automatic && i % 7 == 6;
        if (entry.automatic) {
            auto settings = message ? "Your settings accept requests <cy>with a message</c>." : "Your settings accept requests <cy>without a message</c>.";
            switch (i % 7) {
                case 0: entry.reason = settings; break;
                case 1: entry.regex = true; entry.reason = "It matched your <cg>accept</c> list: <cy>love your levels</c>"; break;
                case 2: entry.api = true; entry.reason = std::string("Your <cy>API</c> said <cg>yes</c>.\n") + settings; break;
                case 3: entry.denied = true; entry.regex = true; entry.reason = "It matched your <cr>deny</c> list: <cy>spam</c>"; break;
                case 4: entry.api = true; entry.denied = true; entry.reason = "Your <cy>API</c> said <cr>no</c>, and you told it to deny those."; break;
                case 5: entry.api = true; entry.regex = true; entry.reason = "Your <cy>API</c> said <cg>yes</c>.\nIt matched your <cg>accept</c> list: <cy>^Nova</c>"; break;
                default: entry.denied = true; entry.regex = true; entry.reason = "It didn't match your <cg>accept</c> list, and you told it to <cr>deny</c> those."; break;
            }
        }
        entry.iconID = i + 1;
        entry.color1 = i % 20;
        entry.color2 = (i * 5) % 20;
        entry.color3 = (i * 3) % 20;
        entry.glow = i % 4 == 0;
        out.push_back(std::move(entry));
        i++;
    }
    return out;
}

static std::vector<Entry> source() {
    if (prefs::get<"example-log", bool>()) { return examples(); }
    return Mod::get()->getSavedValue<std::vector<Entry>>(prefs::saved::history);
}

static std::vector<Entry> savedLooks() {
    return Mod::get()->getSavedValue<std::vector<Entry>>(prefs::saved::looks);
}

void Entry::setLook(GJUserScore* score) {
    int forForm = 0;
    switch (score->m_iconType) {
        case IconType::Cube: forForm = score->m_playerCube; break;
        case IconType::Ship: forForm = score->m_playerShip; break;
        case IconType::Ball: forForm = score->m_playerBall; break;
        case IconType::Ufo: forForm = score->m_playerUfo; break;
        case IconType::Wave: forForm = score->m_playerWave; break;
        case IconType::Robot: forForm = score->m_playerRobot; break;
        case IconType::Spider: forForm = score->m_playerSpider; break;
        case IconType::Swing: forForm = score->m_playerSwing; break;
        case IconType::Jetpack: forForm = score->m_playerJetpack; break;
        default: break;
    }

    iconID = forForm > 0 ? forForm : score->m_iconID;
    iconType = score->m_iconType;
    color1 = score->m_color1;
    color2 = score->m_color2;
    color3 = score->m_color3;
    glow = score->m_glowEnabled;
}

void Entry::copyLook(Entry const& other) {
    iconID = other.iconID;
    iconType = other.iconType;
    color1 = other.color1;
    color2 = other.color2;
    color3 = other.color3;
    glow = other.glow;
}

std::vector<Entry> history::load() {
    auto entries = source();

    std::vector<Entry> unique;
    for (auto& entry : entries) {
        if (std::ranges::none_of(unique, [&](Entry const& kept) { return sameRequest(entry, kept); })) {
            unique.push_back(std::move(entry));
        }
    }
    entries = std::move(unique);

    std::unordered_map<int, Entry> looks;
    for (auto& look : savedLooks()) { looks.emplace(look.accountID, std::move(look)); }

    for (auto& entry : entries) {
        if (entry.accountID <= 0) { continue; }

        if (auto found = looks.find(entry.accountID); found != looks.end()) { entry.copyLook(found->second); }
    }
    return entries;
}

std::unordered_set<int> history::knownLooks() {
    std::unordered_set<int> accounts;
    for (auto const& look : savedLooks()) { accounts.insert(look.accountID); }
    return accounts;
}

void history::refresh(GJUserScore* score) {
    auto entries = Mod::get()->getSavedValue<std::vector<Entry>>(prefs::saved::history);
    bool changed = false;
    for (auto& entry : entries) {
        if (entry.accountID != score->m_accountID) { continue; }
        entry.setLook(score);
        changed = true;
    }
    if (changed) { Mod::get()->setSavedValue(prefs::saved::history, entries); }

    auto looks = savedLooks();
    auto found = std::ranges::find(looks, score->m_accountID, &Entry::accountID);
    if (found == looks.end()) {
        looks.push_back({ .accountID = score->m_accountID });
        found = looks.end() - 1;
    }
    found->setLook(score);
    Mod::get()->setSavedValue(prefs::saved::looks, looks);
}

void history::add(Entry entry) {
    auto entries = Mod::get()->getSavedValue<std::vector<Entry>>(prefs::saved::history);

    if (std::ranges::any_of(entries, [&](Entry const& other) { return sameRequest(entry, other); })) { return; }

    entries.insert(entries.begin(), std::move(entry));
    if (entries.size() > maxEntries) { entries.resize(maxEntries); }
    Mod::get()->setSavedValue(prefs::saved::history, entries);
}

void history::clear() {
    Mod::get()->setSavedValue(prefs::saved::history, std::vector<Entry>());
}

}
