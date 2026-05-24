#include "ExportManager.h"
#include <fstream>
#include <sstream>
#include <iomanip>

ExportManager::ExportManager() = default;

ExportManager::~ExportManager() = default;

ExportManager& ExportManager::GetInstance() {
    static ExportManager instance;
    return instance;
}

std::wstring ExportManager::EscapeJson(const std::wstring& str) {
    std::wstring result;
    for (wchar_t c : str) {
        switch (c) {
        case L'"': result += L"\\\""; break;
        case L'\\': result += L"\\\\"; break;
        case L'\n': result += L"\\n"; break;
        case L'\r': result += L"\\r"; break;
        case L'\t': result += L"\\t"; break;
        default: result += c;
        }
    }
    return result;
}

std::wstring ExportManager::EscapeCsv(const std::wstring& str) {
    std::wstring result = L"\"";
    for (wchar_t c : str) {
        if (c == L'"') {
            result += L"\"\"";
        } else {
            result += c;
        }
    }
    result += L"\"";
    return result;
}

std::wstring ExportManager::EscapeXml(const std::wstring& str) {
    std::wstring result;
    for (wchar_t c : str) {
        switch (c) {
        case L'<': result += L"&lt;"; break;
        case L'>': result += L"&gt;"; break;
        case L'&': result += L"&amp;"; break;
        case L'\"': result += L"&quot;"; break;
        case L'\'': result += L"&apos;"; break;
        default: result += c;
        }
    }
    return result;
}

std::wstring ExportManager::EscapeHtml(const std::wstring& str) {
    return EscapeXml(str);
}

std::wstring ExportManager::FormatTimestamp(const FILETIME& ft) {
    SYSTEMTIME st;
    FileTimeToSystemTime(&ft, &st);

    std::wstringstream ss;
    ss << std::setfill(L'0')
       << st.wYear << L"-"
       << std::setw(2) << st.wMonth << L"-"
       << std::setw(2) << st.wDay << L" "
       << std::setw(2) << st.wHour << L":"
       << std::setw(2) << st.wMinute << L":"
       << std::setw(2) << st.wSecond;

    return ss.str();
}

std::wstring ExportManager::NotificationTypeToString(NotificationType type) {
    switch (type) {
    case NotificationType::Info: return L"Info";
    case NotificationType::Warning: return L"Warning";
    case NotificationType::Error: return L"Error";
    case NotificationType::Success: return L"Success";
    default: return L"Custom";
    }
}

std::wstring ExportManager::NotificationPriorityToString(NotificationPriority priority) {
    switch (priority) {
    case NotificationPriority::Low: return L"Low";
    case NotificationPriority::Normal: return L"Normal";
    case NotificationPriority::High: return L"High";
    case NotificationPriority::Critical: return L"Critical";
    default: return L"Unknown";
    }
}

std::wstring ExportManager::GetExportFilterString(ExportFormat format) {
    switch (format) {
    case ExportFormat::JSON: return L"JSON Files (*.json)\0*.json\0";
    case ExportFormat::CSV: return L"CSV Files (*.csv)\0*.csv\0";
    case ExportFormat::XML: return L"XML Files (*.xml)\0*.xml\0";
    case ExportFormat::HTML: return L"HTML Files (*.html)\0*.html\0";
    default: return L"All Files (*.*)\0*.*\0";
    }
}

std::wstring ExportManager::GetFileExtension(ExportFormat format) {
    switch (format) {
    case ExportFormat::JSON: return L".json";
    case ExportFormat::CSV: return L".csv";
    case ExportFormat::XML: return L".xml";
    case ExportFormat::HTML: return L".html";
    default: return L".txt";
    }
}

bool ExportManager::ExportNotifications(const std::wstring& filePath, const ExportOptions& options) {
    std::vector<NotificationItem> items;

    if (options.useAggregation) {
        items = NotificationStore::GetInstance().GetAggregatedNotifications();
    } else {
        items = NotificationStore::GetInstance().GetAllNotifications();
    }

    std::vector<NotificationItem> filteredItems;
    for (const auto& item : items) {
        if (options.includeRead && options.includeUnread) {
            filteredItems.push_back(item);
        } else if (options.includeRead && item.isRead) {
            filteredItems.push_back(item);
        } else if (options.includeUnread && !item.isRead) {
            filteredItems.push_back(item);
        }
    }

    if (!options.appFilters.empty()) {
        std::vector<NotificationItem> appFiltered;
        for (const auto& item : filteredItems) {
            for (const auto& appFilter : options.appFilters) {
                if (_wcsicmp(item.sourceApp.c_str(), appFilter.c_str()) == 0) {
                    appFiltered.push_back(item);
                    break;
                }
            }
        }
        filteredItems = appFiltered;
    }

    switch (options.format) {
    case ExportFormat::JSON: return ExportToJson(filePath, filteredItems);
    case ExportFormat::CSV: return ExportToCsv(filePath, filteredItems);
    case ExportFormat::XML: return ExportToXml(filePath, filteredItems);
    case ExportFormat::HTML: return ExportToHtml(filePath, filteredItems);
    default: return false;
    }
}

bool ExportManager::ExportToJson(const std::wstring& filePath, const std::vector<NotificationItem>& items) {
    std::wofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << L"{\n  \"notifications\": [\n";

    for (size_t i = 0; i < items.size(); i++) {
        const auto& item = items[i];
        file << L"    {\n";
        file << L"      \"id\": \"" << EscapeJson(item.id) << L"\",\n";
        file << L"      \"sourceApp\": \"" << EscapeJson(item.sourceApp) << L"\",\n";
        file << L"      \"title\": \"" << EscapeJson(item.title) << L"\",\n";
        file << L"      \"message\": \"" << EscapeJson(item.message) << L"\",\n";
        file << L"      \"type\": \"" << NotificationTypeToString(item.type) << L"\",\n";
        file << L"      \"priority\": \"" << NotificationPriorityToString(item.priority) << L"\",\n";
        file << L"      \"timestamp\": \"" << FormatTimestamp(item.timestamp) << L"\",\n";
        file << L"      \"isRead\": " << (item.isRead ? L"true" : L"false") << L",\n";
        file << L"      \"groupCount\": " << item.groupCount << L"\n";
        file << L"    }" << (i < items.size() - 1 ? L"," : L"") << L"\n";
    }

    file << L"  ]\n}";
    file.close();
    return true;
}

bool ExportManager::ExportToCsv(const std::wstring& filePath, const std::vector<NotificationItem>& items) {
    std::wofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << L"ID,Source App,Title,Message,Type,Priority,Timestamp,Is Read,Group Count\n";

    for (const auto& item : items) {
        file << EscapeCsv(item.id) << L","
             << EscapeCsv(item.sourceApp) << L","
             << EscapeCsv(item.title) << L","
             << EscapeCsv(item.message) << L","
             << NotificationTypeToString(item.type) << L","
             << NotificationPriorityToString(item.priority) << L","
             << EscapeCsv(FormatTimestamp(item.timestamp)) << L","
             << (item.isRead ? L"Yes" : L"No") << L","
             << item.groupCount << L"\n";
    }

    file.close();
    return true;
}

bool ExportManager::ExportToXml(const std::wstring& filePath, const std::vector<NotificationItem>& items) {
    std::wofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << L"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    file << L"<Notifications>\n";

    for (const auto& item : items) {
        file << L"  <Notification>\n";
        file << L"    <ID>" << EscapeXml(item.id) << L"</ID>\n";
        file << L"    <SourceApp>" << EscapeXml(item.sourceApp) << L"</SourceApp>\n";
        file << L"    <Title>" << EscapeXml(item.title) << L"</Title>\n";
        file << L"    <Message>" << EscapeXml(item.message) << L"</Message>\n";
        file << L"    <Type>" << NotificationTypeToString(item.type) << L"</Type>\n";
        file << L"    <Priority>" << NotificationPriorityToString(item.priority) << L"</Priority>\n";
        file << L"    <Timestamp>" << EscapeXml(FormatTimestamp(item.timestamp)) << L"</Timestamp>\n";
        file << L"    <IsRead>" << (item.isRead ? L"true" : L"false") << L"</IsRead>\n";
        file << L"    <GroupCount>" << item.groupCount << L"</GroupCount>\n";
        file << L"  </Notification>\n";
    }

    file << L"</Notifications>";
    file.close();
    return true;
}

bool ExportManager::ExportToHtml(const std::wstring& filePath, const std::vector<NotificationItem>& items) {
    std::wofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    file << L"<!DOCTYPE html>\n<html>\n<html lang=\"en\">\n<head>\n";
    file << L"<meta charset=\"UTF-8\">\n";
    file << L"<title>Notification History</title>\n";
    file << L"<style>\n";
    file << L"body { font-family: Segoe UI, Arial, sans-serif; margin: 20px; background: #f5f5f5; }\n";
    file << L"table { border-collapse: collapse; width: 100%; background: white; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }\n";
    file << L"th { background: #0078d4; color: white; padding: 12px; text-align: left; }\n";
    file << L"td { padding: 12px; border-bottom: 1px solid #ddd; }\n";
    file << L"tr:hover { background: #f5f5f5; }\n";
    file << L".unread { font-weight: bold; }\n";
    file << L".info { border-left: 4px solid #0078d4; }\n";
    file << L".warning { border-left: 4px solid #ff8c00; }\n";
    file << L".error { border-left: 4px solid #e81123; }\n";
    file << L".success { border-left: 4px solid #107c10; }\n";
    file << L"</style>\n";
    file << L"</head>\n<body>\n";
    file << L"<h1>Notification History</h1>\n";
    file << L"<p>Total: " << items.size() << L" notifications</p>\n";
    file << L"<table>\n";
    file << L"<tr><th>Time</th><th>App</th><th>Title</th><th>Message</th><th>Type</th><th>Priority</th><th>Status</th></tr>\n";

    for (const auto& item : items) {
        std::wstring typeClass;
        switch (item.type) {
        case NotificationType::Warning: typeClass = L"warning"; break;
        case NotificationType::Error: typeClass = L"error"; break;
        case NotificationType::Success: typeClass = L"success"; break;
        default: typeClass = L"info"; break;
        }

        std::wstring readClass = item.isRead ? L"" : L"unread";

        file << L"<tr class=\"" << typeClass << L" " << readClass << L"\">";
        file << L"<td>" << EscapeHtml(FormatTimestamp(item.timestamp)) << L"</td>";
        file << L"<td>" << EscapeHtml(item.sourceApp) << L"</td>";
        file << L"<td>" << EscapeHtml(item.title) << L"</td>";
        file << L"<td>" << EscapeHtml(item.message) << L"</td>";
        file << L"<td>" << NotificationTypeToString(item.type) << L"</td>";
        file << L"<td>" << NotificationPriorityToString(item.priority) << L"</td>";
        file << L"<td>" << (item.isRead ? L"Read" : L"Unread") << L"</td>";
        file << L"</tr>\n";
    }

    file << L"</table>\n";
    file << L"</body>\n</html>";
    file.close();
    return true;
}
