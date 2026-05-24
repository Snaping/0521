#ifndef COMMON_H
#define COMMON_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vector>
#include <string>
#include <map>
#include <mutex>
#include <thread>
#include <atomic>
#include <queue>
#include <memory>
#include <deque>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

#define MAX_BUFFER_SIZE 8192
#define MAX_CONNECTIONS 1000
#define DEFAULT_PORT 1080
#define DEFAULT_HTTP_PORT 8080

#define WM_UPDATE_CONNECTIONS (WM_USER + 100)
#define WM_UPDATE_TRAFFIC    (WM_USER + 101)
#define WM_ADD_LOG           (WM_USER + 102)

enum ProxyType {
    PROXY_SOCKS5,
    PROXY_HTTP
};

enum AuthMethod {
    AUTH_NONE,
    AUTH_USERPASS
};

struct ConnectionInfo {
    int id;
    SOCKET clientSocket;
    SOCKET remoteSocket;
    ProxyType type;
    char clientIP[32];
    char targetHost[256];
    int targetPort;
    bool isAuthenticated;
    __int64 uploadBytes;
    __int64 downloadBytes;
    time_t startTime;
    bool isActive;
};

struct TrafficStats {
    __int64 totalUpload;
    __int64 totalDownload;
    __int64 uploadSpeed;
    __int64 downloadSpeed;
};

struct ProxyConfig {
    int socks5Port;
    int httpPort;
    bool enableAuth;
    char username[64];
    char password[64];
    bool enableBlacklist;
    bool enableWhitelist;
    bool enableRateLimit;
    __int64 maxUploadSpeed;
    __int64 maxDownloadSpeed;
    bool enableLogging;
    char logPath[MAX_PATH];
};

extern std::mutex g_connectionMutex;
extern std::map<int, ConnectionInfo*> g_connections;
extern std::atomic<int> g_connectionId;
extern TrafficStats g_trafficStats;
extern ProxyConfig g_config;
extern HWND g_mainWnd;

void LogMessage(const char* format, ...);

#endif
