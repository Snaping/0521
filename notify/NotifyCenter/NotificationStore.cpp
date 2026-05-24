#include "NotificationStore.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>

NotificationStore::NotificationStore() = default;

NotificationStore::~NotificationStore() = default;

NotificationStore& NotificationStore::GetInstance() {
    static NotificationStore instance;
    return instance;
}

std::wstring NotificationStore::GenerateNotificationId() {
    static ULONGLONG counter = 0;
    std::wstringstream ss;
    ss << L"NOTIFY_" << GetTickCount64() << L"_" << counter++;
    return ss.str();
}

bool NotificationStore::AddNotification(const NotificationItem& item) {
    std::lock_guard<std::mutex> lock(mutex_);

    NotificationItem newItem = item;
    if (newItem.id.empty()) {
        newItem.id = GenerateNotificationId();
    }

    auto it = idIndex_.find(newItem.id);
    if (it != idIndex_.end()) {
        return false;
    }

    GetSystemTimeAsFileTime(&newItem.timestamp);
    newItem.isRead = false;
    newItem.groupKey = newItem.sourceApp + L"|" + newItem.title;

    notifications_.push_back(newItem);
    idIndex_[newItem.id] = notifications_.size() - 1;

    UpdateGroupInfo();
    return true;
}

bool NotificationStore::RemoveNotification(const std::wstring& id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = idIndex_.find(id);
    if (it == idIndex_.end()) {
        return false;
    }

    size_t index = it->second;
    notifications_.erase(notifications_.begin() + index);
    idIndex_.erase(it);

    for (auto& pair : idIndex_) {
        if (pair.second > index) {
            pair.second--;
        }
    }

    UpdateGroupInfo();
    return true;
}

bool NotificationStore::UpdateNotification(const std::wstring& id, const NotificationItem& item) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = idIndex_.find(id);
    if (it == idIndex_.end()) {
        return false;
    }

    notifications_[it->second] = item;
    notifications_[it->second].id = id;
    return true;
}

NotificationItem* NotificationStore::GetNotification(const std::wstring& id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = idIndex_.find(id);
    if (it == idIndex_.end()) {
        return nullptr;
    }

    return &notifications_[it->second];
}

std::vector<NotificationItem> NotificationStore::GetAllNotifications() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<NotificationItem> result = notifications_;
    std::sort(result.begin(), result.end(), [](const NotificationItem& a, const NotificationItem& b) {
        return CompareFileTime(&a.timestamp, &b.timestamp) > 0;
    });

    return result;
}

std::vector<NotificationItem> NotificationStore::GetUnreadNotifications() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<NotificationItem> result;
    for (const auto& item : notifications_) {
        if (!item.isRead) {
            result.push_back(item);
        }
    }

    std::sort(result.begin(), result.end(), [](const NotificationItem& a, const NotificationItem& b) {
        return CompareFileTime(&a.timestamp, &b.timestamp) > 0;
    });

    return result;
}

std::vector<NotificationItem> NotificationStore::GetNotificationsByApp(const std::wstring& appName) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<NotificationItem> result;
    for (const auto& item : notifications_) {
        if (_wcsicmp(item.sourceApp.c_str(), appName.c_str()) == 0) {
            result.push_back(item);
        }
    }

    std::sort(result.begin(), result.end(), [](const NotificationItem& a, const NotificationItem& b) {
        return CompareFileTime(&a.timestamp, &b.timestamp) > 0;
    });

    return result;
}

std::vector<NotificationItem> NotificationStore::GetNotificationsByType(NotificationType type) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<NotificationItem> result;
    for (const auto& item : notifications_) {
        if (item.type == type) {
            result.push_back(item);
        }
    }

    std::sort(result.begin(), result.end(), [](const NotificationItem& a, const NotificationItem& b) {
        return CompareFileTime(&a.timestamp, &b.timestamp) > 0;
    });

    return result;
}

std::vector<NotificationItem> NotificationStore::GetNotificationsByPriority(NotificationPriority priority) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<NotificationItem> result;
    for (const auto& item : notifications_) {
        if (item.priority == priority) {
            result.push_back(item);
        }
    }

    std::sort(result.begin(), result.end(), [](const NotificationItem& a, const NotificationItem& b) {
        return CompareFileTime(&a.timestamp, &b.timestamp) > 0;
    });

    return result;
}

std::vector<NotificationItem> NotificationStore::GetNotificationsByTimeRange(const FILETIME& from, const FILETIME& to) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<NotificationItem> result;
    for (const auto& item : notifications_) {
        if (CompareFileTime(&item.timestamp, &from) >= 0 &&
            CompareFileTime(&item.timestamp, &to) <= 0) {
            result.push_back(item);
        }
    }

    std::sort(result.begin(), result.end(), [](const NotificationItem& a, const NotificationItem& b) {
        return CompareFileTime(&a.timestamp, &b.timestamp) > 0;
    });

    return result;
}

void NotificationStore::MarkAsRead(const std::wstring& id) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = idIndex_.find(id);
    if (it != idIndex_.end()) {
        notifications_[it->second].isRead = true;
    }
}

void NotificationStore::MarkAllAsRead() {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& item : notifications_) {
        item.isRead = true;
    }
}

void NotificationStore::ClearAll() {
    std::lock_guard<std::mutex> lock(mutex_);

    notifications_.clear();
    idIndex_.clear();
}

void NotificationStore::ClearByApp(const std::wstring& appName) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto newEnd = std::remove_if(notifications_.begin(), notifications_.end(),
        [&appName](const NotificationItem& item) {
            return _wcsicmp(item.sourceApp.c_str(), appName.c_str()) == 0;
        });

    notifications_.erase(newEnd, notifications_.end());

    idIndex_.clear();
    for (size_t i = 0; i < notifications_.size(); i++) {
        idIndex_[notifications_[i].id] = i;
    }

    UpdateGroupInfo();
}

size_t NotificationStore::GetTotalCount() {
    std::lock_guard<std::mutex> lock(mutex_);
    return notifications_.size();
}

size_t NotificationStore::GetUnreadCount() {
    std::lock_guard<std::mutex> lock(mutex_);

    size_t count = 0;
    for (const auto& item : notifications_) {
        if (!item.isRead) {
            count++;
        }
    }
    return count;
}

void NotificationStore::UpdateGroupInfo() {
    std::unordered_map<std::wstring, int> groupCounts;

    for (auto& item : notifications_) {
        item.groupKey = item.sourceApp + L"|" + item.title;
        groupCounts[item.groupKey]++;
    }

    for (auto& item : notifications_) {
        item.groupCount = groupCounts[item.groupKey];
    }
}

std::vector<NotificationItem> NotificationStore::GetAggregatedNotifications() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::unordered_map<std::wstring, NotificationItem> groups;

    for (const auto& item : notifications_) {
        std::wstring key = item.sourceApp + L"|" + item.title;

        auto it = groups.find(key);
        if (it == groups.end()) {
            groups[key] = item;
            groups[key].groupCount = 1;
        } else {
            it->second.groupCount++;
            if (CompareFileTime(&item.timestamp, &it->second.timestamp) > 0) {
                it->second.timestamp = item.timestamp;
                it->second.message = item.message;
            }
        }
    }

    std::vector<NotificationItem> result;
    for (const auto& pair : groups) {
        result.push_back(pair.second);
    }

    std::sort(result.begin(), result.end(), [](const NotificationItem& a, const NotificationItem& b) {
        return CompareFileTime(&a.timestamp, &b.timestamp) > 0;
    });

    return result;
}

std::vector<std::wstring> NotificationStore::GetAllAppNames() {
    std::lock_guard<std::mutex> lock(mutex_);

    std::vector<std::wstring> apps;
    std::unordered_map<std::wstring, bool> seen;

    for (const auto& item : notifications_) {
        if (!item.sourceApp.empty() && seen.find(item.sourceApp) == seen.end()) {
            apps.push_back(item.sourceApp);
            seen[item.sourceApp] = true;
        }
    }

    return apps;
}

bool NotificationStore::SaveToFile(const std::wstring& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::wofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << notifications_.size() << std::endl;

    for (const auto& item : notifications_) {
        file << item.id << L"|"
             << item.sourceApp << L"|"
             << item.title << L"|"
             << item.message << L"|"
             << static_cast<int>(item.type) << L"|"
             << static_cast<int>(item.priority) << L"|"
             << item.timestamp.dwLowDateTime << L"|"
             << item.timestamp.dwHighDateTime << L"|"
             << (item.isRead ? 1 : 0) << L"|"
             << item.iconPath << std::endl;
    }

    file.close();
    return true;
}

bool NotificationStore::LoadFromFile(const std::wstring& filePath) {
    std::lock_guard<std::mutex> lock(mutex_);

    std::wifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    notifications_.clear();
    idIndex_.clear();

    size_t count = 0;
    file >> count;
    file.ignore();

    for (size_t i = 0; i < count; i++) {
        std::wstring line;
        std::getline(file, line);

        std::vector<std::wstring> parts;
        size_t pos = 0;
        std::wstring token;
        size_t fieldCount = 0;

        while (fieldCount < 9 && (pos = line.find(L'|')) != std::wstring::npos) {
            token = line.substr(0, pos);
            parts.push_back(token);
            line.erase(0, pos + 1);
            fieldCount++;
        }
        parts.push_back(line);

        if (parts.size() >= 10) {
            NotificationItem item;
            item.id = parts[0];
            item.sourceApp = parts[1];
            item.title = parts[2];
            item.message = parts[3];
            item.type = static_cast<NotificationType>(std::stoi(parts[4]));
            item.priority = static_cast<NotificationPriority>(std::stoi(parts[5]));
            item.timestamp.dwLowDateTime = std::stoul(parts[6]);
            item.timestamp.dwHighDateTime = std::stoul(parts[7]);
            item.isRead = (parts[8] == L"1");
            item.iconPath = parts[9];
            item.groupKey = item.sourceApp + L"|" + item.title;

            notifications_.push_back(item);
            idIndex_[item.id] = notifications_.size() - 1;
        }
    }

    file.close();
    UpdateGroupInfo();
    return true;
}
