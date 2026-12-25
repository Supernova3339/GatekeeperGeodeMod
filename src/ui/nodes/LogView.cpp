#include "LogView.hpp"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <unordered_set>

#include "../../core/AutoAccept.hpp"
#include "../../data/prefs.hpp"
#include "../ui.hpp"

using namespace geode::prelude;

namespace gatekeeper::ui {

using history::Entry;

constexpr float rowHeight = 40.f;
// config to avoid ratelimits
constexpr size_t maxFetches = 20;
constexpr float giveUpSeconds = 8.f;
constexpr float fetchDelay = 1.f;

// set of accounts we already have data on
//
// refresh hook hopefully works with this
static std::unordered_set<int> fetched;

static void applyLook(SimplePlayer* icon, Entry const& look) {
    auto gm = GameManager::get();
    icon->updatePlayerFrame(look.iconID, look.iconType);
    icon->setColor(gm->colorForIdx(look.color1));
    icon->setSecondColor(gm->colorForIdx(look.color2));
    if (look.glow) {
        icon->setGlowOutline(gm->colorForIdx(look.color3));
        icon->enableCustomGlowColor(gm->colorForIdx(look.color3));
    } else {
        icon->disableGlowOutline();
        icon->disableCustomGlowColor();
    }
    // the glow setters only store the color, this is what draws it
    icon->updateColors();
}

static std::string botReason(std::string reason) {
    constexpr auto intro = "The <cb>mod</c> got this one for you, paws off! :3\n\n";
    if (reason.empty()) { return std::string(intro) + "<cy>Handled before reasons got saved, sowwy!</c>"; }
    if (reason.starts_with("Your settings")) { return intro + reason; }
    return reason;
}

static std::string timeAgo(int64_t then) {
    int64_t secs = std::max<int64_t>(std::time(nullptr) - then, 0);
    if (secs < 60) { return "just now"; }
    if (secs < 3600) { return fmt::format("{}m ago", secs / 60); }
    if (secs < 86400) { return fmt::format("{}h ago", secs / 3600); }
    return fmt::format("{}d ago", secs / 86400);
}

LogView::~LogView() {
    auto glm = GameLevelManager::get();
    if (glm->m_userInfoDelegate == this) { glm->m_userInfoDelegate = nullptr; }
}

LogView* LogView::create(CCSize size) {
    auto ret = new LogView();
    if (ret->init(size)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool LogView::init(CCSize size) {
    if (!CCNode::init()) { return false; }
    this->setContentSize(size);

    this->setAnchorPoint({ .5f, .5f });

    m_scroll = ScrollLayer::create(size);
    m_scroll->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout(0.f));
    this->addChildAtPosition(m_scroll, Anchor::Center);

    m_empty = CCNode::create();
    m_empty->setAnchorPoint({ .5f, .5f });
    m_empty->setContentSize({ size.width, 30.f });
    m_empty->setLayout(RowLayout::create()
        ->setAxisAlignment(AxisAlignment::Center)
        ->setGap(10.f)
        ->setAutoScale(false));

    m_emptyLabel = Label::create("Nothing here yet", "goldFont.fnt");
    m_emptyLabel->setScale(.6f);
    m_empty->addChild(m_emptyLabel);

    auto sad = CCSprite::createWithSpriteFrameName("particle_330_001.png");
    limitNodeSize(sad, { 24.f, 24.f }, 1.f, .1f);
    m_empty->addChild(sad);

    m_empty->updateLayout();
    this->addChildAtPosition(m_empty, Anchor::Center);
    m_empty->setZOrder(10);

    this->reload();
    return true;
}

size_t LogView::visibleRows() const {
    return static_cast<size_t>(std::ceil(m_scroll->getContentHeight() / rowHeight));
}

void LogView::refresh() {
    fetched.clear();
    this->load(true);
}

void LogView::reload() {
    this->load(false);
}

void LogView::giveUp() {
    m_blocking = false;
    this->updateLoading();
}

void LogView::load(bool block) {
    m_fetchTimer.cancel();
    m_giveUpTimer.cancel();
    m_answered = 0;
    m_entries = history::load();
    this->rebuild();

    m_blocking = block;
    auto known = history::knownLooks();
    size_t visible = this->visibleRows();
    for (size_t i = 0; i < m_entries.size() && i < visible; i++) {
        auto id = m_entries[i].accountID;
        if (id > 0 && !known.contains(id)) { m_blocking = true; }
    }
    if (m_blocking) { m_giveUpTimer.after(giveUpSeconds, [this] { this->giveUp(); }); }

    m_queue.clear();
    for (auto const& entry : m_entries) {
        if (entry.accountID <= 0 || fetched.contains(entry.accountID)) { continue; }
        if (m_queue.size() >= maxFetches) { break; }
        m_queue.push_back(entry.accountID);
    }
    this->fetchNext();
}

bool LogView::isLoading() const {
    return m_blocking && (m_fetching || !m_queue.empty()) && m_answered < this->visibleRows();
}

void LogView::onLoading(geode::Function<void(bool)> callback) {
    m_onLoading = std::move(callback);
}

void LogView::updateLoading() {
    bool loading = this->isLoading();
    m_scroll->setVisible(!loading);
    if (m_onLoading) { m_onLoading(loading); }
}

void LogView::fetchNext() {
    if (m_queue.empty() || AutoAccept::get()->isRunning()) {
        m_queue.clear();
        m_fetching = false;
        this->updateLoading();
        return;
    }

    int id = m_queue.front();
    m_queue.erase(m_queue.begin());
    fetched.insert(id);

    m_fetching = true;
    this->updateLoading();

    prefs::trace("asking for the icon of account {}", id);

    auto glm = GameLevelManager::get();
    glm->m_userInfoDelegate = this;
    glm->getGJUserInfo(id);
}

void LogView::afterFetch() {
    auto glm = GameLevelManager::get();
    if (glm->m_userInfoDelegate == this) { glm->m_userInfoDelegate = nullptr; }

    m_fetching = false;
    m_answered++;
    this->updateLoading();
    m_fetchTimer.after(fetchDelay, [this] { this->fetchNext(); });
}

void LogView::getUserInfoFinished(GJUserScore* score) {
    Entry look;
    look.setLook(score);
    prefs::trace("got account {}: icon {} type {} colors {} {} {} glow {}", score->m_accountID, look.iconID, static_cast<int>(look.iconType), look.color1, look.color2, look.color3, look.glow);
    for (auto const& [id, icon] : m_icons) {
        if (id == score->m_accountID) { applyLook(icon, look); }
    }

    for (auto& entry : m_entries) {
        if (entry.accountID == score->m_accountID) { entry.setLook(score); }
    }

    history::refresh(score);
    this->afterFetch();
}

void LogView::userInfoChanged(GJUserScore*) {}

void LogView::getUserInfoFailed(int) {
    this->afterFetch();
}

void LogView::setFilter(std::string filter) {
    m_filter = string::toLower(filter);
    this->rebuild();
}

CCNode* LogView::createCell(Entry const& entry, float width, bool odd) {
    auto shade = odd ? ccColor4B { 194, 114, 62, 255 } : ccColor4B { 161, 88, 44, 255 };

    auto cell = CCNode::create();
    cell->setContentSize({ width, rowHeight });

    auto bg = CCLayerColor::create(shade, width, rowHeight);
    bg->ignoreAnchorPointForPosition(false);
    cell->addChildAtPosition(bg, Anchor::Center);

    auto row = CCNode::create();
    row->setAnchorPoint({ .5f, .5f });
    row->setContentSize({ width * .97f, rowHeight });
    row->setLayout(RowLayout::create()
        ->setAxisAlignment(AxisAlignment::Start)
        ->setCrossAxisAlignment(AxisAlignment::Center)
        ->setGap(9.f)
        ->setAutoScale(false));

    auto icon = SimplePlayer::create(entry.iconID);
    applyLook(icon, entry);
    if (entry.accountID > 0) { m_icons.emplace_back(entry.accountID, icon); }
    icon->setScale(.85f);

    // use layout to determine sizing
    auto holder = CCNode::create();
    holder->setContentSize({ rowHeight * .8f, rowHeight * .8f });
    holder->addChildAtPosition(icon, Anchor::Center);
    row->addChild(holder);

    auto texts = CCNode::create();
    texts->setAnchorPoint({ 0.f, .45f });
    texts->setLayout(ColumnLayout::create()
        ->setAxisReverse(true)
        ->setAxisAlignment(AxisAlignment::Center)
        ->setCrossAxisAlignment(AxisAlignment::Start)
        ->setCrossAxisLineAlignment(AxisAlignment::Start)
        ->setAutoScale(false)
        ->setGap(4.f));

    auto nameLabel = Label::create(entry.name, "goldFont.fnt");
    nameLabel->setScale(.6f);
    auto name = Button::createWithNode(nameLabel, [accountID = entry.accountID](Button*) {
        if (accountID > 0) { ProfilePage::create(accountID, false)->show(); }
    });
    auto nameMenu = CCMenu::create();
    nameMenu->ignoreAnchorPointForPosition(false);
    nameMenu->setContentSize(name->getContentSize());
    nameMenu->addChildAtPosition(name, Anchor::Center);
    texts->addChild(nameMenu);

    auto when = timeAgo(entry.time);
    auto info = Label::create(when, "chatFont.fnt");
    info->setScale(.7f);
    info->setOpacity(190);
    texts->addChild(info);

    texts->setContentSize({ std::max(name->getContentWidth(), info->getScaledContentWidth()), rowHeight });
    texts->updateLayout();
    row->addChild(texts);

    row->updateLayout();
    cell->addChildAtPosition(row, Anchor::Center);

    auto edge = CCNode::create();
    edge->setAnchorPoint({ .5f, .5f });
    edge->setContentSize({ width * .955f, rowHeight });

    auto buttons = CCMenu::create();
    buttons->setAnchorPoint({ 1.f, .5f });
    buttons->setContentSize({ 0.f, rowHeight });
    buttons->setLayout(RowLayout::create()
        ->setAxisAlignment(AxisAlignment::End)
        ->setAutoScale(false)
        ->setAutoGrowAxis(0.f)
        ->setGap(4.f));

    auto addButton = [buttons](std::string const& frame, bool lit, geode::Function<void()> onClick) {
        auto sprite = CCSprite::createWithSpriteFrameName(frame.c_str());
        if (!sprite) { return; }
        limitNodeSize(sprite, { rowHeight * .7f, rowHeight * .7f }, 1.f, .1f);
        if (!lit) { sprite->setOpacity(120); }
        buttons->addChild(Button::createWithNode(sprite, [onClick = std::move(onClick)](Button*) mutable { onClick(); }));
    };

    std::string frame;
    std::string title;
    auto why = entry.reason;
    if (entry.api) {
        frame = "apiIcon.png"_spr;
        title = "Web Said So";
    } else if (entry.regex) {
        frame = "regexIcon.png"_spr;
        title = "Regex Said So";
    } else if (entry.automatic) {
        frame = "botIcon.png"_spr;
        title = "On Autopilot";
        why = botReason(std::move(why));
    }
    if (!frame.empty()) {
        addButton(frame, true, [title = std::move(title), why = std::move(why)] {
            FLAlertLayer::create(title.c_str(), why, "OK")->show();
        });
    }

    auto status = Label::create(entry.denied ? "Denied" : "Accepted", "bigFont.fnt");
    status->setScale(.35f);
    status->setColor(entry.denied ? ui::colors::s_denied : ui::colors::s_accepted);
    buttons->addChild(status);

    addButton("accountBtn_messages_001.png", entry.hadMessage, [entry] {
        std::string text = entry.message;
        // for early review builds, handles old vs. new data:
        if (text.empty()) {
            text = entry.hadMessage ? "<cy>Handled before messages got saved, sowwy!</c>" : "<cy>No message!</c>";
        }
        MessagePopup::create(text, entry.accountID)->show();
    });

    buttons->updateLayout();
    edge->addChildAtPosition(buttons, Anchor::Right);
    cell->addChildAtPosition(edge, Anchor::Center);

    return cell;
}

void LogView::rebuild() {
    auto content = m_scroll->m_contentLayer;
    content->removeAllChildren();
    m_icons.clear();

    float width = m_scroll->getContentWidth();
    m_shown = 0;
    for (auto const& entry : m_entries) {
        if (!m_filter.empty() && string::toLower(entry.name).find(m_filter) == std::string::npos) { continue; }

        content->addChild(this->createCell(entry, width, m_shown % 2 == 1));
        m_shown++;
    }
    content->updateLayout();
    m_scroll->moveToTop();

    prefs::trace("log view: {} of {} entries shown", m_shown, m_entries.size());

    m_emptyLabel->setText(m_entries.empty() ? "Nothing here yet" : "Nobody matches that");
    m_empty->updateLayout();
    m_empty->setVisible(m_shown == 0);
}

bool LogView::isEmpty() const { return m_entries.empty(); }

std::string LogView::label() const {
    if (m_entries.empty()) { return ""; }
    if (m_filter.empty()) {
        auto denied = static_cast<size_t>(std::ranges::count(m_entries, true, &Entry::denied));
        if (denied == 0) { return fmt::format("{} {}", m_entries.size(), m_entries.size() == 1 ? "request" : "requests"); }
        return fmt::format("{} accepted, {} denied", m_entries.size() - denied, denied);
    }
    return fmt::format("Found: {} / {}", m_shown, m_entries.size());
}

constexpr float flagSize = 30.f;

MessagePopup* MessagePopup::create(std::string text, int accountID) {
    auto ret = new MessagePopup();
    if (ret->init(std::move(text), accountID)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool MessagePopup::init(std::string text, int accountID) {
    if (!Popup::init(CCSize { 340.f, 190.f })) { return false; }
    this->setID("message-popup"_spr);
    this->setTitle("Message");

    auto area = Label::createRich(std::move(text), "chatFont.fnt");
    area->setID("message-label"_spr);
    area->setAlignment(Label::Alignment::Center);
    area->setMaxWidth(m_size.width * .85f);
    m_mainLayer->addChildAtPosition(area, Anchor::Center);

    auto ok = Button::createWithNode(ButtonSprite::create("OK"), [this](Button*) {
        this->onClose(nullptr);
    });
    ok->setID("ok-button"_spr);
    m_buttonMenu->addChildAtPosition(ok, Anchor::Bottom, { 0.f, ok->getContentHeight() });

    if (accountID <= 0) { return true; }

    auto flag = CCSprite::createWithSpriteFrameName("GJ_reportBtn_001.png");
    if (!flag) {
        log::warn("couldn't find the report button sprite, no report button");
        return true;
    }
    limitNodeSize(flag, { flagSize, flagSize }, 1.f, .1f);

    auto report = Button::createWithNode(flag, [accountID](Button*) {
        auto score = GameLevelManager::get()->userInfoForAccountID(accountID);
        if (!score) {
            ui::showToast("Still sniffing out that player, try again!", NotificationIcon::Warning, 1.5f);
            return;
        }
        ReportPopup::createForUser(score)->show();
    });

    m_buttonMenu->addChildAtPosition(report, Anchor::BottomLeft, ccp(report->getContentWidth() * .3f, report->getContentHeight() * .3f));

    return true;
}

}
