#include <Geode/modify/FRequestProfilePage.hpp>
#include <Geode/modify/InfoAlertButton.hpp>

#include "../core/AutoAccept.hpp"
#include "../data/history.hpp"
#include "../data/prefs.hpp"
#include "../ui/nodes/LogView.hpp"
#include "../ui/ui.hpp"
#include "../utils/utils.hpp"

using namespace geode::prelude;
using namespace gatekeeper;

static gatekeeper::utils::SpamGuard refreshes;

class $modify(AutoRequestsPage, FRequestProfilePage) {
    struct Fields {
        ui::SidebarLooks looks;
        ui::SidebarLooks logLooks;
        int total = -1;
        Ref<ui::LogView> view;
        Ref<LoadingCircle> circle;
        bool loading = false;
        CCObject* refreshListener = nullptr;
        SEL_MenuHandler refreshSelector = nullptr;
        Button* trash = nullptr;
        std::string oldLabel;
        std::string oldTitle;
        std::string oldSearch;
        bool refreshWasVisible = true;
        std::vector<Ref<CCSprite>> overlays;
        std::vector<std::tuple<CCMenuItem*, CCObject*, SEL_MenuHandler>> tabHandlers;
        std::vector<std::pair<Ref<CCNode>, bool>> hidden;
    };

    CCLabelBMFont* titleLabel() {
        return typeinfo_cast<CCLabelBMFont*>(this->getChildByIDRecursive("title-label"));
    }

    void setTotal(int total) {
        m_fields->total = total;

        if (m_fields->looks) { m_fields->looks.setLit(total > 0); }
    }

    void setupPageInfo(std::string info, char const* key) {
        FRequestProfilePage::setupPageInfo(info, key);

        if (m_sent || !m_query.empty()) { return; }
        this->setTotal(AutoAccept::totalFromPageInfo(info, -1));
    }

    void loadFRequestsFailed(char const* key, GJErrorCode code) {
        FRequestProfilePage::loadFRequestsFailed(key, code);

        if (m_fields->view) {
            m_errorLabel->setVisible(false);
            if (m_wrongLabel) { m_wrongLabel->setVisible(false); }
        }

        if (code != GJErrorCode::NotFound || m_sent || !m_query.empty()) { return; }
        this->setTotal(0);
    }

    void onAcceptAll() {
        if (m_fields->total == 0) {
            FLAlertLayer::create(
                "No Requests",
                "No <cy>pending requests</c> right now!\n<cg>New ones show up here</c> :3",
                "OK"
            )->show();
            return;
        }

        if (AutoAccept::get()->isRunning()) {
            ui::showToast("Already handling friend requests", NotificationIcon::Warning);
            return;
        }

        createQuickPopup(
            "Handle Requests",
            "Go through all your <cy>pending requests</c>?\n<cy>Your settings will decide who gets through the</c> <cr>Gatekeeper</c>",
            "Cancel", "Go",
            [](FLAlertLayer*, bool go) {
                if (go) { AutoAccept::get()->start(); }
            }
        );
    }

    void setLoading(bool loading) {
        if (loading == m_fields->loading) { return; }
        m_fields->loading = loading;

        if (!loading) {
            if (!m_fields->circle) { return; }
            m_fields->circle->fadeAndRemove();
            m_fields->circle = nullptr;
            return;
        }

        auto circle = LoadingCircle::create();
        circle->setParentLayer(this);
        circle->show();
        circle->setTouchEnabled(false);
        m_fields->circle = circle;
    }

    void syncLog() {
        auto view = m_fields->view;
        if (!view) { return; }

        if (auto title = this->titleLabel()) { title->setString("Request Log"); }
        m_pageLabel->setString(view->label().c_str());
        m_prevButton->setVisible(false);
        m_nextButton->setVisible(false);
        if (m_fields->trash) { m_fields->trash->setVisible(!view->isEmpty()); }
    }

    void grayOutSelectedTab() {
        auto id = m_ignored ? "ignored-button" : (m_sent ? "sent-button" : "inbox-button");
        if (auto tab = this->getChildByIDRecursive(id)) { m_fields->overlays = ui::createGrayCopies(tab); }
    }

    void makeTrash() {
        auto right = m_mainLayer->getChildByID("bottom-right-menu");
        if (!right) {
            log::warn("couldn't find the bottom right menu, no trash button");
            return;
        }

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png");
        limitNodeSize(sprite, m_refreshButton->getContentSize(), 1.f, .1f);
        auto trash = Button::createWithNode(sprite, [this](Button*) { this->askClear(); });

        auto menu = CCMenu::create();
        menu->setID("bottom-left-menu"_spr);
        menu->setAnchorPoint(right->getAnchorPoint());
        menu->setContentSize(right->getContentSize());
        menu->setLayout(ColumnLayout::create()
            ->setAxisAlignment(AxisAlignment::Start)
            ->setAxisReverse(false)
            ->ignoreInvisibleChildren(false));
        menu->addChild(trash);
        menu->updateLayout();

        m_mainLayer->addChild(menu, right->getZOrder());
        menu->setPosition({ CCDirector::get()->getWinSize().width - right->getPositionX(), right->getPositionY() });
        handleTouchPriority(this);
        m_fields->trash = trash;
    }

    void attachLog() {
        auto view = m_fields->view;
        view->removeFromParent();

        auto list = m_listLayer->getChildByID("list-view");
        if (list) { list->setVisible(false); }

        m_listLayer->addChildAtPosition(view, Anchor::Center, CCPointZero, false);
        view->setZOrder(list ? list->getZOrder() : 0);
    }

    void setLogInfo(bool on) {
        if (auto info = this->getChildByIDRecursive("info-button")) {
            info->setUserObject("custom-info"_spr, CCBool::create(on));
        }
    }

    void enterLog() {
        if (!m_listLayer) { return; }

        auto view = ui::LogView::create(m_listLayer->getContentSize());
        if (!view) { return; }
        m_fields->view = view;
        this->setLogInfo(true);
        view->onLoading([this](bool loading) { this->setLoading(loading); });
        this->setLoading(view->isLoading());
        this->attachLog();

        for (auto id : { "select-all-button", "mark-read-button", "ignore-button", "selection-strip", "selected-count-label", "error-label", "loading-circle" }) {
            auto node = this->getChildByIDRecursive(id);
            if (!node) { continue; }
            m_fields->hidden.emplace_back(node, node->isVisible());
            node->setVisible(false);
        }

        if (!m_fields->trash) { this->makeTrash(); }

        m_fields->refreshWasVisible = m_refreshButton->isVisible();
        m_refreshButton->setVisible(true);

        if (m_wrongLabel) {
            m_fields->hidden.emplace_back(m_wrongLabel, m_wrongLabel->isVisible());
            m_wrongLabel->setVisible(false);
        }

        m_fields->oldSearch = m_searchInput->getString();
        view->setFilter(m_fields->oldSearch);

        m_fields->oldLabel = m_pageLabel->getString();
        if (auto title = this->titleLabel()) { m_fields->oldTitle = title->getString(); }
        m_fields->logLooks.setLit(true);
        this->grayOutSelectedTab();

        this->syncLog();
        handleTouchPriority(this);
    }

    void leaveLog() {
        this->setLogInfo(false);
        this->setLoading(false);
        m_fields->view->removeFromParent();
        m_fields->view = nullptr;
        if (auto list = m_listLayer->getChildByID("list-view")) { list->setVisible(true); }

        for (auto [node, visible] : m_fields->hidden) { node->setVisible(visible); }
        m_fields->hidden.clear();
        if (m_fields->trash) { m_fields->trash->setVisible(false); }
        m_refreshButton->setVisible(m_fields->refreshWasVisible);

        m_pageLabel->setString(m_fields->oldLabel.c_str());
        if (auto title = this->titleLabel()) { title->setString(m_fields->oldTitle.c_str()); }
        m_searchInput->setString(m_fields->oldSearch);
        m_prevButton->setVisible(m_pageStartIdx != 0);
        m_nextButton->setVisible(m_pageStartIdx + m_pageEndIdx < m_itemCount);

        m_fields->logLooks.setLit(false);
        for (auto& copy : m_fields->overlays) { copy->removeFromParent(); }
        m_fields->overlays.clear();
    }

    void askClear() {
        createQuickPopup("Clear Log", "Forget everyone in the <cy>log</c>?\n<cr>This can't be undone!</c>", "Cancel", "Clear", [this](auto, bool confirmed) {
            if (!confirmed || !m_fields->view) { return; }
            history::clear();
            m_fields->view->reload();
            this->syncLog();
        });
    }

    void setupCommentsBrowser(CCArray* scores) {
        FRequestProfilePage::setupCommentsBrowser(scores);

        if (!m_fields->view) { return; }
        this->attachLog();
        this->syncLog();
    }

    void onUpdate(CCObject* sender) {
        if (!m_fields->view) { return FRequestProfilePage::onUpdate(sender); }
        m_fields->view->refresh();
        this->syncLog();
    }

    void textChanged(CCTextInputNode* input) {
        if (!m_fields->view) { return FRequestProfilePage::textChanged(input); }
        m_fields->view->setFilter(input->getString());
        this->syncLog();
    }

    void onClearSearch(CCObject* sender) {
        if (!m_fields->view) { return FRequestProfilePage::onClearSearch(sender); }
        m_searchInput->setString("");
        m_fields->view->setFilter("");
        this->syncLog();
    }

    void onGlobalSearch(CCObject* sender) {
        if (m_fields->view) { return; }
        FRequestProfilePage::onGlobalSearch(sender);
    }

    void loadPage(int page) {
        if (!m_fields->view) { return FRequestProfilePage::loadPage(page); }
        m_fields->view->refresh();
        this->syncLog();
    }

    void forceReloadRequests(bool sent) {
        if (!m_fields->view) { return FRequestProfilePage::forceReloadRequests(sent); }
        m_fields->view->reload();
        this->syncLog();
    }

    void onRefresh(CCObject* sender) {
        if (refreshes.tooFast()) {
            FLAlertLayer::create("Slow Down!", "Refreshing this fast can get you <cr>rate limited</c> by the servers!\nGive it a few seconds :3", "OK")->show();
            return;
        }

        if (m_fields->view) {
            m_fields->view->refresh();
            this->syncLog();
            return;
        }
        if (m_fields->refreshListener && m_fields->refreshSelector) { (m_fields->refreshListener->*m_fields->refreshSelector)(sender); }
    }

    void onTab(CCObject* sender) {
        if (m_fields->view) { this->leaveLog(); }

        for (auto& [item, listener, selector] : m_fields->tabHandlers) {
            if (item != sender || !listener || !selector) { continue; }
            (listener->*selector)(sender);
            return;
        }
    }

    bool init(bool sent) {
        if (!FRequestProfilePage::init(sent)) { return false; }

        if (sent) { return true; }

        if (m_refreshButton) {
            m_fields->refreshListener = m_refreshButton->m_pListener;
            m_fields->refreshSelector = m_refreshButton->m_pfnSelector;
            m_refreshButton->setTarget(this, menu_selector(AutoRequestsPage::onRefresh));
        }

        if (AutoAccept::takeInboxStale() && m_fields->refreshListener && m_fields->refreshSelector) {
            // wait a tick, the page is still starting its own load
            this->runAction(CCSequence::create(
                CCDelayTime::create(0.1f),
                CallFuncExt::create([this] { (m_fields->refreshListener->*m_fields->refreshSelector)(nullptr); }),
                nullptr
            ));
        }

        for (auto id : { "inbox-button", "sent-button", "ignored-button" }) {
            auto item = typeinfo_cast<CCMenuItem*>(this->getChildByIDRecursive(id));
            if (!item) { continue; }

            m_fields->tabHandlers.emplace_back(item, item->m_pListener, item->m_pfnSelector);
            item->setTarget(this, menu_selector(AutoRequestsPage::onTab));
        }

        auto logLooks = ui::SidebarLooks::fromFrame("logBtn.png"_spr);
        if (!logLooks) { return true; }
        logLooks.setLit(false);
        m_fields->logLooks = logLooks;

        ui::addSidebarButton(this, logLooks.holder, "log-button"_spr, [this](Button*) {
            if (!m_fields->view) { this->enterLog(); }
        });

        if (prefs::logOnly()) { return true; }

        auto looks = ui::SidebarLooks::fromFrame("autoBtn.png"_spr);
        if (!looks) { return true; }
        looks.setLit(m_fields->total > 0);
        m_fields->looks = looks;

        ui::addSidebarButton(this, looks.holder, "auto-accept-button"_spr, [this](Button*) {
            this->onAcceptAll();
        });

        return true;
    }
};

// modify FRequestProfilePage's info pop so it shows different info on Request Log page
class $modify(LogInfoButton, InfoAlertButton) {
    void activate() override {
        auto custom = typeinfo_cast<CCBool*>(this->getUserObject("custom-info"_spr));
        if (!custom || !custom->getValue()) { return InfoAlertButton::activate(); }

        FLAlertLayer::create(
            nullptr,
            "Request Log",
            "Every request that got dealt with, <cy>newest first</c>.\n"
            "The mod did these for you, tap an icon to see why! :3\n"
            "<cb>Bot</c> is your settings, the <cg>funnel</c> is a regex list, the <cy>globe</c> is for if it was handled by your API.\n"
            "The <cr>trash</c> in the bottom left clears the current <cp>Request Log</c> activity.\n"
            "The <cj>envelope</c> shows what they have wrote for their message!",
            "OK",
            nullptr,
            420.f
        )->show();
    }
};
