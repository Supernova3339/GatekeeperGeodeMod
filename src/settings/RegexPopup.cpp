#include "RegexPopup.hpp"

#include <Geode/ui/TextInput.hpp>

#include "../core/filter.hpp"
#include "../ui/palette.hpp"

using namespace geode::prelude;

constexpr float rowHeight = 32.f;

RegexPopup* RegexPopup::create(std::string title, std::string example, std::vector<std::string> lines, Function<void(std::vector<std::string>)> onChange) {
    auto ret = new RegexPopup();
    if (ret->init(std::move(title), std::move(example), std::move(lines), std::move(onChange))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool RegexPopup::init(std::string title, std::string example, std::vector<std::string> lines, Function<void(std::vector<std::string>)> onChange) {
    auto win = CCDirector::get()->getWinSize();
    if (!Popup::init(CCSize { std::min(win.width * .8f, 460.f), std::min(win.height * .9f, 290.f) })) { return false; }
    this->setID("regex-popup"_spr);
    this->setTitle(title);
    m_lines = std::move(lines);
    m_example = std::move(example);
    m_onChange = std::move(onChange);

    CCSize listSize { m_size.width * .92f, m_size.height - 135.f };

    auto column = CCNode::create();
    column->setID("content"_spr);
    column->setAnchorPoint({ .5f, .5f });
    column->setContentSize({ m_size.width * .94f, listSize.height + 60.f });
    column->setLayout(ColumnLayout::create()
        ->setAxisReverse(true)
        ->setAxisAlignment(AxisAlignment::Center)
        ->setGap(6.f)
        ->setAutoScale(false));

    auto list = CCNode::create();
    list->setID("pattern-list"_spr);
    list->setAnchorPoint({ .5f, .5f });
    list->setContentSize(listSize);

    auto bg = CCScale9Sprite::create("square02b_001.png", { 0.f, 0.f, 80.f, 80.f });
    bg->setContentSize(listSize);
    bg->setColor({ 0, 0, 0 });
    bg->setOpacity(90);
    list->addChildAtPosition(bg, Anchor::Center);

    m_scroll = ScrollLayer::create(listSize);
    m_scroll->setID("pattern-scroll"_spr);
    m_scroll->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout(4.f));
    list->addChildAtPosition(m_scroll, Anchor::Center);

    m_empty = Label::create("No patterns yet, hit Add! :3", "bigFont.fnt");
    m_empty->setID("empty-label"_spr);
    m_empty->setScale(.4f);
    list->addChildAtPosition(m_empty, Anchor::Center);
    column->addChild(list);

    auto test = CCNode::create();
    test->setID("try-row"_spr);
    test->setContentSize({ listSize.width, 30.f });
    test->setLayout(RowLayout::create()
        ->setAxisAlignment(AxisAlignment::Center)
        ->setGap(8.f)
        ->setAutoScale(false));

    auto tryIt = Label::create("Try it", "bigFont.fnt");
    tryIt->setScale(.4f);
    test->addChild(tryIt);

    auto input = TextInput::create((listSize.width - tryIt->getScaledContentWidth() - 20.f) / .8f, "a name or a message");
    input->setID("try-input"_spr);
    input->setScale(.8f);
    input->setCallback([this](std::string const& text) {
        m_test = text;
        this->updateMarks();
    });
    test->addChild(input);
    test->updateLayout();
    column->addChild(test);

    m_summary = Label::create("", "bigFont.fnt");
    m_summary->setID("summary-label"_spr);
    m_summary->setScale(.4f);
    column->addChild(m_summary);

    column->updateLayout();
    m_mainLayer->addChildAtPosition(column, Anchor::Center);

    auto buttons = CCMenu::create();
    buttons->setID("buttons"_spr);
    buttons->setContentSize({ m_size.width * .6f, 40.f });
    buttons->setLayout(RowLayout::create()
        ->setAxisAlignment(AxisAlignment::Center)
        ->setGap(10.f)
        ->setAutoScale(false));
    auto add = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Add"), [this](auto) {
        m_lines.push_back("");
        this->rebuild(true);
    });
    add->setID("add-button"_spr);
    buttons->addChild(add);

    auto ok = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("OK"), [this](auto) {
        this->onClose(nullptr);
    });
    ok->setID("ok-button"_spr);
    buttons->addChild(ok);
    buttons->updateLayout();
    m_mainLayer->addChildAtPosition(buttons, Anchor::Bottom, { 0.f, 25.f });

    auto info = CCMenuItemExt::createSpriteExtra(CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png"), [](auto) {
        FLAlertLayer::create(
            "Regex Cheat Sheet",
            "<cg>a|b</c> means a or b\n"
            "<cg>.*</c> means anything at all\n"
            "<cg>s?</c> makes the s optional\n"
            "<cg>^</c> and <cg>$</c> are the start and the end\n"
            "<cg>\\.</c> is a dot (punctuation)\n"
            "<cg>(a|b)</c> groups things\n\n"
            "It looks at the <cy>name</c> and the <cy>message</c> and is not case-sensitive!",
            "OK"
        )->show();
    });
    info->setID("info-button"_spr);
    m_buttonMenu->addChildAtPosition(info, Anchor::TopRight, ccp(-info->getContentWidth() * .75f, -info->getContentHeight() * .75f));

    this->rebuild();
    return true;
}

void RegexPopup::rebuild(bool toBottom) {
    auto content = m_scroll->m_contentLayer;
    content->removeAllChildren();
    m_icons.clear();
    m_empty->setVisible(m_lines.empty());

    float width = m_scroll->getContentWidth();
    for (size_t i = 0; i < m_lines.size(); i++) {
        auto row = CCNode::create();
        row->setID("pattern-row"_spr);
        row->setContentSize({ width, rowHeight });
        row->setLayout(RowLayout::create()
            ->setAxisAlignment(AxisAlignment::Center)
            ->setGap(8.f)
            ->setAutoScale(false));

        auto icon = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
        icon->setID("status-icon"_spr);
        limitNodeSize(icon, { 16.f, 16.f }, 1.f, .1f);
        m_icons.push_back(icon);

        auto input = TextInput::create((width - 16.f - 26.f - 16.f - 24.f) / .8f, m_example);
        input->setScale(.8f);
        input->setID("pattern-input"_spr);
        input->setAlignment(Label::Alignment::Left);
        input->setString(m_lines[i]);
        input->setCallback([this, i](std::string const& text) {
            m_lines[i] = text;
            this->updateMarks();
            this->changed();
        });
        row->addChild(input);
        row->addChild(icon);

        auto trash = CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png");
        limitNodeSize(trash, { 22.f, 22.f }, 1.f, .1f);
        auto menu = CCMenu::create();
        menu->setID("trash-menu"_spr);
        menu->setContentSize({ 26.f, 26.f });
        menu->addChildAtPosition(CCMenuItemExt::createSpriteExtra(trash, [this, i](auto) {
            queueInMainThread([self = Ref<RegexPopup>(this), i] {
                self->m_lines.erase(self->m_lines.begin() + i);
                self->rebuild();
                self->changed();
            });
        }), Anchor::Center);
        row->addChild(menu);

        row->updateLayout();
        content->addChild(row);
    }

    content->updateLayout();
    if (toBottom && content->getContentHeight() > m_scroll->getContentHeight()) {
        content->setPositionY(0.f);
    } else {
        m_scroll->scrollToTop();
    }
    this->updateMarks();
}

void RegexPopup::updateMarks() {
    bool testing = !m_test.empty();
    size_t total = 0;
    size_t broken = 0;
    size_t hits = 0;

    for (size_t i = 0; i < m_lines.size() && i < m_icons.size(); i++) {
        auto line = string::trim(m_lines[i]);
        bool bad = filter::problem(line).has_value();
        bool hit = testing && !bad && !line.empty() && filter::matches(line, m_test);
        if (!line.empty()) { total++; }
        if (bad) { broken++; }
        if (hit) { hits++; }

        auto frame = bad ? "exMark_001.png" : "GJ_completesIcon_001.png";
        m_icons[i]->setDisplayFrame(CCSpriteFrameCache::get()->spriteFrameByName(frame));
        limitNodeSize(m_icons[i], { 16.f, 16.f }, 1.f, .1f);
        m_icons[i]->setOpacity(line.empty() || (testing && !bad && !hit) ? 90 : 255);
    }

    if (broken > 0) {
        m_summary->setText(fmt::format("{} broken, sowwy!", broken));
        m_summary->setColor(palette::error);
    } else if (!testing) {
        m_summary->setText(total == 0 ? "Nothing to try yet :3" : "Type something in the box to try them!");
        m_summary->setColor(palette::muted);
    } else if (hits > 0) {
        m_summary->setText(fmt::format("Caught by {} of {}!", hits, total));
        m_summary->setColor(palette::success);
    } else {
        m_summary->setText("Nothing catches that");
        m_summary->setColor(palette::warning);
    }
}

void RegexPopup::changed() {
    std::vector<std::string> lines;
    for (auto const& raw : m_lines) {
        auto line = string::trim(raw);
        if (!line.empty()) { lines.push_back(std::move(line)); }
    }
    m_onChange(std::move(lines));
}
