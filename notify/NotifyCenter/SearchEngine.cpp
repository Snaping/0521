#include "SearchEngine.h"
#include <algorithm>
#include <map>

SearchEngine::SearchEngine() = default;

SearchEngine::~SearchEngine() = default;

SearchEngine& SearchEngine::GetInstance() {
    static SearchEngine instance;
    return instance;
}

bool SearchEngine::ContainsKeyword(const std::wstring& text, const std::wstring& keyword) {
    if (keyword.empty()) {
        return true;
    }

    std::wstring lowerText = text;
    std::wstring lowerKeyword = keyword;

    CharUpperBuff(lowerText.data(), static_cast<DWORD>(lowerText.length()));
    CharUpperBuff(lowerKeyword.data(), static_cast<DWORD>(lowerKeyword.length()));

    return lowerText.find(lowerKeyword) != std::wstring::npos;
}

bool SearchEngine::MatchCriteria(const NotificationItem& item, const SearchCriteria& criteria) {
    if (!criteria.keyword.empty()) {
        bool foundInTitle = ContainsKeyword(item.title, criteria.keyword);
        bool foundInMessage = ContainsKeyword(item.message, criteria.keyword);
        bool foundInApp = ContainsKeyword(item.sourceApp, criteria.keyword);

        if (!foundInTitle && !foundInMessage && !foundInApp) {
            return false;
        }
    }

    if (!criteria.appName.empty() && _wcsicmp(item.sourceApp.c_str(), criteria.appName.c_str()) != 0) {
        return false;
    }

    if (criteria.type != NotificationType::Custom && item.type != criteria.type) {
        return false;
    }

    if (criteria.priority != NotificationPriority::Low && item.priority != criteria.priority) {
        return false;
    }

    if (criteria.hasDateFrom && CompareFileTime(&item.timestamp, &criteria.dateFrom) < 0) {
        return false;
    }

    if (criteria.hasDateTo && CompareFileTime(&item.timestamp, &criteria.dateTo) > 0) {
        return false;
    }

    if (criteria.onlyUnread && item.isRead) {
        return false;
    }

    return true;
}

std::vector<NotificationItem> SearchEngine::Search(const SearchCriteria& criteria) {
    return AdvancedSearch(criteria);
}

std::vector<NotificationItem> SearchEngine::SearchByKeyword(const std::wstring& keyword) {
    SearchCriteria criteria;
    criteria.keyword = keyword;
    return AdvancedSearch(criteria);
}

std::vector<NotificationItem> SearchEngine::AdvancedSearch(const SearchCriteria& criteria) {
    std::vector<NotificationItem> allItems;

    if (criteria.useAggregation) {
        allItems = NotificationStore::GetInstance().GetAggregatedNotifications();
    } else {
        allItems = NotificationStore::GetInstance().GetAllNotifications();
    }

    std::vector<NotificationItem> results;
    for (const auto& item : allItems) {
        if (MatchCriteria(item, criteria)) {
            results.push_back(item);
        }
    }

    return results;
}

std::vector<std::pair<std::wstring, int>> SearchEngine::GetTopApps(int count) {
    std::vector<NotificationItem> allItems = NotificationStore::GetInstance().GetAllNotifications();

    std::unordered_map<std::wstring, int> appCounts;
    for (const auto& item : allItems) {
        appCounts[item.sourceApp]++;
    }

    std::vector<std::pair<std::wstring, int>> sortedApps(appCounts.begin(), appCounts.end());
    std::sort(sortedApps.begin(), sortedApps.end(),
        [](const auto& a, const auto& b) { return a.second > b.second; });

    if (static_cast<int>(sortedApps.size()) > count) {
        sortedApps.resize(count);
    }

    return sortedApps;
}

std::vector<std::pair<NotificationType, int>> SearchEngine::GetTypeDistribution() {
    std::vector<NotificationItem> allItems = NotificationStore::GetInstance().GetAllNotifications();

    std::map<NotificationType, int> typeCounts;
    for (const auto& item : allItems) {
        typeCounts[item.type]++;
    }

    std::vector<std::pair<NotificationType, int>> result(typeCounts.begin(), typeCounts.end());
    return result;
}

std::vector<std::pair<NotificationPriority, int>> SearchEngine::GetPriorityDistribution() {
    std::vector<NotificationItem> allItems = NotificationStore::GetInstance().GetAllNotifications();

    std::map<NotificationPriority, int> priorityCounts;
    for (const auto& item : allItems) {
        priorityCounts[item.priority]++;
    }

    std::vector<std::pair<NotificationPriority, int>> result(priorityCounts.begin(), priorityCounts.end());
    return result;
}
