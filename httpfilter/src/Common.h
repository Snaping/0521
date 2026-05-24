#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include <atomic>
#include <functional>
#include <sstream>
#include <iomanip>

#define PROXY_PORT 8888
#define WM_UPDATE_UI (WM_USER + 100)
#define WM_REQUEST_ADDED (WM_USER + 101)

struct HttpHeader {
    std::string name;
    std::string value;
};

struct HttpRequest {
    uint64_t id;
    std::string method;
    std::string url;
    std::string host;
    uint16_t port;
    std::string path;
    std::string protocol;
    std::vector<HttpHeader> headers;
    std::string body;
    std::string raw;
    SYSTEMTIME startTime;
    bool isHttps;
};

struct HttpResponse {
    uint64_t id;
    uint64_t requestId;
    int statusCode;
    std::string statusText;
    std::string protocol;
    std::vector<HttpHeader> headers;
    std::string body;
    std::string raw;
    SYSTEMTIME endTime;
    uint64_t bodySize;
};

struct HttpTransaction {
    uint64_t id;
    HttpRequest request;
    HttpResponse response;
    bool hasResponse;
    std::string getHost() const { return request.host; }
    std::string getMethod() const { return request.method; }
    int getStatusCode() const { return hasResponse ? response.statusCode : 0; }
    std::string getUrl() const { return request.url; }
    std::string getContentType() const;
    uint64_t getBodySize() const { return hasResponse ? response.bodySize : 0; }
};

inline std::string to_string(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    std::string str(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &str[0], size, NULL, NULL);
    str.pop_back();
    return str;
}

inline std::wstring to_wstring(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, NULL, 0);
    std::wstring wstr(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], size);
    wstr.pop_back();
    return wstr;
}

inline std::string formatTime(const SYSTEMTIME& st) {
    char buf[64];
    sprintf_s(buf, "%02d:%02d:%02d.%03d", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return std::string(buf);
}

inline std::string getStatusColor(int statusCode) {
    if (statusCode >= 200 && statusCode < 300) return "#008000";
    if (statusCode >= 300 && statusCode < 400) return "#0000FF";
    if (statusCode >= 400 && statusCode < 500) return "#FF0000";
    if (statusCode >= 500) return "#FF8000";
    return "#808080";
}
