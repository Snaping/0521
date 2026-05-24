#ifndef PROXY_SERVER_H
#define PROXY_SERVER_H

#include "common.h"

class ProxyServer {
public:
    static ProxyServer& GetInstance();
    
    bool Start();
    void Stop();
    bool IsRunning() const;
    
    void SetSocks5Port(int port);
    void SetHttpPort(int port);
    int GetSocks5Port() const;
    int GetHttpPort() const;
    
private:
    ProxyServer();
    ~ProxyServer();
    
    static DWORD WINAPI Socks5ListenerThread(LPVOID param);
    static DWORD WINAPI HttpListenerThread(LPVOID param);
    static DWORD WINAPI MonitorThread(LPVOID param);
    
    SOCKET m_socks5Socket;
    SOCKET m_httpSocket;
    HANDLE m_socks5Thread;
    HANDLE m_httpThread;
    HANDLE m_monitorThread;
    bool m_isRunning;
    
    int m_socks5Port;
    int m_httpPort;
};

#endif
