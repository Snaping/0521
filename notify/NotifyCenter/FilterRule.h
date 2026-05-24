#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <regex>
#include "NotificationStore.h"

enum class FilterAction {
    Allow,
    Block,
    MarkAsRead,
    HighPriority,
    LowPriority
};

enum class FilterCondition {
    AppName,
    TitleContains,
    MessageContains,
    PriorityAbove,
    PriorityBelow,
    TypeIs,
    TimeAfter,
    TimeBefore
};

struct FilterRuleItem {
    std::wstring id;
    std::wstring name;
    bool isEnabled;
    FilterAction action;
    FilterCondition condition;
    std::wstring pattern;
    bool useRegex;
    int priority;
};

class FilterRuleManager {
public:
    static FilterRuleManager& GetInstance();

    bool AddRule(const FilterRuleItem& rule);
    bool RemoveRule(const std::wstring& id);
    bool UpdateRule(const std::wstring& id, const FilterRuleItem& rule);
    FilterRuleItem* GetRule(const std::wstring& id);
    std::vector<FilterRuleItem> GetAllRules();
    std::vector<FilterRuleItem> GetEnabledRules();

    bool ShouldProcessNotification(const NotificationItem& notification);
    FilterAction GetActionForNotification(const NotificationItem& notification);
    NotificationItem ApplyFilters(const NotificationItem& notification);

    void EnableRule(const std::wstring& id);
    void DisableRule(const std::wstring& id);

    bool SaveRules(const std::wstring& filePath);
    bool LoadRules(const std::wstring& filePath);

private:
    FilterRuleManager();
    ~FilterRuleManager();
    FilterRuleManager(const FilterRuleManager&) = delete;
    FilterRuleManager& operator=(const FilterRuleManager&) = delete;

    bool MatchCondition(const FilterRuleItem& rule, const NotificationItem& notification);
    std::wstring GenerateRuleId();

    std::vector<FilterRuleItem> rules_;
    std::mutex mutex_;
};
