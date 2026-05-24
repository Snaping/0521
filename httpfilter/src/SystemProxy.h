#pragma once
#include "Common.h"

class SystemProxy {
public:
    static SystemProxy& instance();

    bool setProxy(uint16_t port);
    bool restoreProxy();
    bool isProxySet() const { return m_proxySet; }
    uint16_t getProxyPort() const { return m_proxyPort; }

private:
    SystemProxy();
    ~SystemProxy();

    bool m_proxySet;
    uint16_t m_proxyPort;
    std::wstring m_originalProxy;
    bool m_originalProxyEnable;

    bool setInternetOption(DWORD option, const void* value, DWORD size);
    bool getInternetOption(DWORD option, void* value, DWORD& size);
};
