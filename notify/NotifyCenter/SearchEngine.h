#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <functional>
#include "NotificationStore.h"

struct SearchCriteria {
    std::wstring keyword;
    std::wstring appName;
    NotificationType type;
    NotificationPriority priority;
    FILETIME dateFrom;
    FILETIME dateTo;
    bool hasDateFrom;
    bool hasDateTo;
    bool onlyUnread;
    bool useAggregation;

    SearchCriteria() : type(NotificationType::Custom), priority(NotificationPriority::Low),
        hasDateFrom(false), hasDateTo(false), onlyUnread(false), useAggregation(false) {}
};

class SearchEngine {
public:
    static SearchEngine& GetInstance();

    std::vector<NotificationItem> Search(const SearchCriteria& criteria);
    std::vector<NotificationItem> SearchByKeyword(const std::wstring& keyword);
    std::vector<NotificationItem> AdvancedSearch(const SearchCriteria& criteria);

    std::vector<std::pair<std::wstring, int>> GetTopApps(int count = 10);
    std::vector<std::pair<NotificationType, int>> GetTypeDistribution();
    std::vector<std::pair<NotificationPriority, int>> GetPriorityDistribution();

private:
    SearchEngine();
    ~SearchEngine();
    SearchEngine(const SearchEngine&) = delete;
    SearchEngine& operator=(const SearchEngine&) = delete;

    bool MatchCriteria(const NotificationItem& item, const SearchCriteria& criteria);
    bool ContainsKeyword(const std::wstring& text, const std::wstring& keyword);
};
