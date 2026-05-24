#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <mutex>
#include <unordered_map>

enum class NotificationPriority {
    Low,
    Normal,
    High,
    Critical
};

enum class NotificationType {
    Info,
    Warning,
    Error,
    Success,
    Custom
};

struct NotificationItem {
    std::wstring id;
    std::wstring sourceApp;
    std::wstring title;
    std::wstring message;
    std::wstring iconPath;
    NotificationType type;
    NotificationPriority priority;
    FILETIME timestamp;
    bool isRead;
    bool isArchived;
    std::wstring groupKey;
    int groupCount;
};

class NotificationStore {
public:
    static NotificationStore& GetInstance();

    bool AddNotification(const NotificationItem& item);
    bool RemoveNotification(const std::wstring& id);
    bool UpdateNotification(const std::wstring& id, const NotificationItem& item);
    NotificationItem* GetNotification(const std::wstring& id);
    std::vector<NotificationItem> GetAllNotifications();
    std::vector<NotificationItem> GetUnreadNotifications();
    std::vector<NotificationItem> GetNotificationsByApp(const std::wstring& appName);
    std::vector<NotificationItem> GetNotificationsByType(NotificationType type);
    std::vector<NotificationItem> GetNotificationsByPriority(NotificationPriority priority);
    std::vector<NotificationItem> GetNotificationsByTimeRange(const FILETIME& from, const FILETIME& to);

    void MarkAsRead(const std::wstring& id);
    void MarkAllAsRead();
    void ClearAll();
    void ClearByApp(const std::wstring& appName);

    size_t GetTotalCount();
    size_t GetUnreadCount();

    bool SaveToFile(const std::wstring& filePath);
    bool LoadFromFile(const std::wstring& filePath);

    std::vector<NotificationItem> GetAggregatedNotifications();
    std::vector<std::wstring> GetAllAppNames();

private:
    NotificationStore();
    ~NotificationStore();
    NotificationStore(const NotificationStore&) = delete;
    NotificationStore& operator=(const NotificationStore&) = delete;

    std::vector<NotificationItem> notifications_;
    std::unordered_map<std::wstring, size_t> idIndex_;
    std::mutex mutex_;

    std::wstring GenerateNotificationId();
    void UpdateGroupInfo();
};
