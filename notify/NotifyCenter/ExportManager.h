#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include "NotificationStore.h"

enum class ExportFormat {
    JSON,
    CSV,
    XML,
    HTML
};

struct ExportOptions {
    ExportFormat format;
    bool includeRead;
    bool includeUnread;
    bool useAggregation;
    std::wstring dateFrom;
    std::wstring dateTo;
    std::vector<std::wstring> appFilters;

    ExportOptions() : format(ExportFormat::JSON), includeRead(true), includeUnread(true),
        useAggregation(false) {}
};

class ExportManager {
public:
    static ExportManager& GetInstance();

    bool ExportNotifications(const std::wstring& filePath, const ExportOptions& options);
    bool ExportToJson(const std::wstring& filePath, const std::vector<NotificationItem>& items);
    bool ExportToCsv(const std::wstring& filePath, const std::vector<NotificationItem>& items);
    bool ExportToXml(const std::wstring& filePath, const std::vector<NotificationItem>& items);
    bool ExportToHtml(const std::wstring& filePath, const std::vector<NotificationItem>& items);

    std::wstring GetExportFilterString(ExportFormat format);
    std::wstring GetFileExtension(ExportFormat format);

private:
    ExportManager();
    ~ExportManager();
    ExportManager(const ExportManager&) = delete;
    ExportManager& operator=(const ExportManager&) = delete;

    std::wstring EscapeJson(const std::wstring& str);
    std::wstring EscapeCsv(const std::wstring& str);
    std::wstring EscapeXml(const std::wstring& str);
    std::wstring EscapeHtml(const std::wstring& str);
    std::wstring FormatTimestamp(const FILETIME& ft);
    std::wstring NotificationTypeToString(NotificationType type);
    std::wstring NotificationPriorityToString(NotificationPriority priority);
};
