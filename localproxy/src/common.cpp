#include "common.h"

std::mutex g_connectionMutex;
std::map<int, ConnectionInfo*> g_connections;
std::atomic<int> g_connectionId(0);
TrafficStats g_trafficStats = {0};
ProxyConfig g_config = {
    DEFAULT_PORT,
    DEFAULT_HTTP_PORT,
    false,
    "admin",
    "123456",
    false,
    false,
    false,
    1024 * 1024,
    1024 * 1024,
    true,
    "proxy.log"
};
HWND g_mainWnd = NULL;

void LogMessage(const char* format, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    if (g_mainWnd) {
        COPYDATASTRUCT cds = {0};
        cds.dwData = 0;
        cds.cbData = (DWORD)strlen(buffer) + 1;
        cds.lpData = buffer;
        SendMessage(g_mainWnd, WM_ADD_LOG, 0, (LPARAM)&cds);
    }
    
    printf("%s\n", buffer);
}
