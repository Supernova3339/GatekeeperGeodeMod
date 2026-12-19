#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include "../data/history.hpp"

class LogView final : public cocos2d::CCNode, public UserInfoDelegate {
    std::vector<history::Entry> m_entries;
    std::string m_filter;
    size_t m_shown = 0;
    geode::ScrollLayer* m_scroll = nullptr;
    cocos2d::CCNode* m_empty = nullptr;
    geode::Label* m_emptyLabel = nullptr;
    std::vector<std::pair<int, geode::Ref<SimplePlayer>>> m_icons;
    std::vector<int> m_queue;
    geode::Function<void(bool)> m_onLoading;
    bool m_fetching = false;
    bool m_blocking = false;
    size_t m_answered = 0;

    bool init(cocos2d::CCSize size);
    void rebuild();
    cocos2d::CCNode* createCell(history::Entry const& entry, float width, bool odd);
    void fetchNext(float);
    void updateLoading();
    void giveUp(float);
    void afterFetch();
    void load(bool block);
    size_t visibleRows() const;

    void getUserInfoFinished(GJUserScore* score) override;
    void getUserInfoFailed(int id) override;
    void userInfoChanged(GJUserScore*) override {}

public:
    ~LogView() override;

    static LogView* create(cocos2d::CCSize size);

    std::string label() const;
    bool isEmpty() const;
    void setFilter(std::string filter);
    void reload();
    void refresh();

    void onLoading(geode::Function<void(bool)> callback);
    bool isLoading() const;
};
