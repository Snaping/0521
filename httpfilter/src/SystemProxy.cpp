#include "SystemProxy.h"
#include <wininet.h>
#pragma comment(lib, "wininet.lib")

SystemProxy& SystemProxy::instance() {
    static SystemProxy inst;
    return inst;
}

SystemProxy::SystemProxy() : m_proxySet(false), m_proxyPort(0), m_originalProxyEnable(false) {
}

SystemProxy::~SystemProxy() {
    if (m_proxySet) {
        restoreProxy();
    }
}

bool SystemProxy::setInternetOption(DWORD option, const void* value, DWORD size) {
    HINTERNET hInternet = InternetOpen(L"HttpFilter", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!hInternet) return false;

    BOOL result = InternetSetOption(hInternet, option, (LPVOID)value, size);
    InternetCloseHandle(hInternet);
    return result == TRUE;
}

bool SystemProxy::getInternetOption(DWORD option, void* value, DWORD& size) {
    HINTERNET hInternet = InternetOpen(L"HttpFilter", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!hInternet) return false;

    BOOL result = InternetQueryOption(hInternet, option, value, &size);
    InternetCloseHandle(hInternet);
    return result == TRUE;
}

bool SystemProxy::setProxy(uint16_t port) {
    if (m_proxySet) {
        restoreProxy();
    }

    INTERNET_PROXY_INFO proxyInfo = {0};
    DWORD size = sizeof(INTERNET_PROXY_INFO) + 1024;
    std::vector<BYTE> buffer(size);
    INTERNET_PROXY_INFO* pOrigInfo = (INTERNET_PROXY_INFO*)buffer.data();

    if (getInternetOption(INTERNET_OPTION_PROXY, pOrigInfo, size)) {
        m_originalProxyEnable = (pOrigInfo->dwAccessType == INTERNET_OPEN_TYPE_PROXY);
        if (pOrigInfo->lpszProxy) {
            m_originalProxy = pOrigInfo->lpszProxy;
        }
    }

    std::wstring proxyServer = L"127.0.0.1:" + std::to_wstring(port);
    std::wstring proxyOverride = L"<local>;";

    INTERNET_PER_CONN_OPTION_LIST connList = {0};
    std::vector<INTERNET_PER_CONN_OPTION> options(5);

    options[0].dwOption = INTERNET_PER_CONN_FLAGS;
    options[0].Value.dwValue = PROXY_TYPE_DIRECT | PROXY_TYPE_PROXY;

    options[1].dwOption = INTERNET_PER_CONN_PROXY_SERVER;
    options[1].Value.pszValue = (LPTSTR)proxyServer.c_str();

    options[2].dwOption = INTERNET_PER_CONN_PROXY_BYPASS;
    options[2].Value.pszValue = (LPTSTR)proxyOverride.c_str();

    options[3].dwOption = INTERNET_PER_CONN_AUTOCONFIG_URL;
    options[3].Value.pszValue = NULL;

    options[4].dwOption = INTERNET_PER_CONN_AUTODISCOVERY_FLAGS;
    options[4].Value.dwValue = 0;

    connList.dwSize = sizeof(INTERNET_PER_CONN_OPTION_LIST);
    connList.pszConnection = NULL;
    connList.dwOptionCount = (DWORD)options.size();
    connList.pOptions = options.data();

    if (!InternetSetOption(NULL, INTERNET_OPTION_PER_CONNECTION_OPTION, &connList, sizeof(connList))) {
        return false;
    }

    InternetSetOption(NULL, INTERNET_OPTION_REFRESH, NULL, 0);
    InternetSetOption(NULL, INTERNET_OPTION_SETTINGS_CHANGED, NULL, 0);

    m_proxySet = true;
    m_proxyPort = port;
    return true;
}

bool SystemProxy::restoreProxy() {
    if (!m_proxySet) return true;

    INTERNET_PER_CONN_OPTION_LIST connList = {0};
    std::vector<INTERNET_PER_CONN_OPTION> options(2);

    if (m_originalProxyEnable && !m_originalProxy.empty()) {
        options[0].dwOption = INTERNET_PER_CONN_FLAGS;
        options[0].Value.dwValue = PROXY_TYPE_DIRECT | PROXY_TYPE_PROXY;

        options[1].dwOption = INTERNET_PER_CONN_PROXY_SERVER;
        options[1].Value.pszValue = (LPTSTR)m_originalProxy.c_str();
    } else {
        options[0].dwOption = INTERNET_PER_CONN_FLAGS;
        options[0].Value.dwValue = PROXY_TYPE_DIRECT;

        options[1].dwOption = INTERNET_PER_CONN_PROXY_SERVER;
        options[1].Value.pszValue = NULL;
    }

    connList.dwSize = sizeof(INTERNET_PER_CONN_OPTION_LIST);
    connList.pszConnection = NULL;
    connList.dwOptionCount = 2;
    connList.pOptions = options.data();

    InternetSetOption(NULL, INTERNET_OPTION_PER_CONNECTION_OPTION, &connList, sizeof(connList));
    InternetSetOption(NULL, INTERNET_OPTION_REFRESH, NULL, 0);
    InternetSetOption(NULL, INTERNET_OPTION_SETTINGS_CHANGED, NULL, 0);

    m_proxySet = false;
    return true;
}
