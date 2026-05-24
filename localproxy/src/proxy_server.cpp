#include "proxy_server.h"
#include "socks5.h"
#include "httpproxy.h"
#include "traffic.h"
#include "logger.h"

ProxyServer::ProxyServer() 
    : m_socks5Socket(INVALID_SOCKET), 
      m_httpSocket(INVALID_SOCKET),
      m_socks5Thread(NULL), 
      m_httpThread(NULL),
      m_monitorThread(NULL),
      m_isRunning(false),
      m_socks5Port(DEFAULT_PORT),
      m_httpPort(DEFAULT_HTTP_PORT) {
}

ProxyServer::~ProxyServer() {
    Stop();
}

ProxyServer& ProxyServer::GetInstance() {
    static ProxyServer instance;
    return instance;
}

DWORD WINAPI ProxyServer::Socks5ListenerThread(LPVOID param) {
    ProxyServer* server = (ProxyServer*)param;
    
    while (server->m_isRunning) {
        sockaddr_in clientAddr;
        int addrLen = sizeof(clientAddr);
        
        SOCKET clientSocket = accept(server->m_socks5Socket, (sockaddr*)&clientAddr, &addrLen);
        if (clientSocket == INVALID_SOCKET) {
            if (server->m_isRunning) {
                Sleep(100);
            }
            continue;
        }
        
        u_long mode = 0;
        ioctlsocket(clientSocket, FIONBIO, &mode);
        
        CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)Socks5Proxy::HandleConnection, 
                     (LPVOID)clientSocket, 0, NULL);
    }
    
    return 0;
}

DWORD WINAPI ProxyServer::HttpListenerThread(LPVOID param) {
    ProxyServer* server = (ProxyServer*)param;
    
    while (server->m_isRunning) {
        sockaddr_in clientAddr;
        int addrLen = sizeof(clientAddr);
        
        SOCKET clientSocket = accept(server->m_httpSocket, (sockaddr*)&clientAddr, &addrLen);
        if (clientSocket == INVALID_SOCKET) {
            if (server->m_isRunning) {
                Sleep(100);
            }
            continue;
        }
        
        u_long mode = 0;
        ioctlsocket(clientSocket, FIONBIO, &mode);
        
        CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)HttpProxy::HandleConnection, 
                     (LPVOID)clientSocket, 0, NULL);
    }
    
    return 0;
}

DWORD WINAPI ProxyServer::MonitorThread(LPVOID param) {
    ProxyServer* server = (ProxyServer*)param;
    
    while (server->m_isRunning) {
        Sleep(1000);
        TrafficManager::GetInstance().UpdateSpeed();
        
        if (g_mainWnd) {
            PostMessage(g_mainWnd, WM_UPDATE_TRAFFIC, 0, 0);
        }
    }
    
    return 0;
}

bool ProxyServer::Start() {
    if (m_isRunning) {
        return true;
    }
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        LOG_ERROR("WSAStartup failed");
        return false;
    }
    
    m_socks5Socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socks5Socket == INVALID_SOCKET) {
        LOG_ERROR("Failed to create SOCKS5 socket");
        WSACleanup();
        return false;
    }
    
    BOOL opt = TRUE;
    setsockopt(m_socks5Socket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons((u_short)m_socks5Port);
    
    if (bind(m_socks5Socket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        LOG_ERROR("Failed to bind SOCKS5 socket");
        closesocket(m_socks5Socket);
        WSACleanup();
        return false;
    }
    
    if (listen(m_socks5Socket, SOMAXCONN) == SOCKET_ERROR) {
        LOG_ERROR("Failed to listen on SOCKS5 socket");
        closesocket(m_socks5Socket);
        WSACleanup();
        return false;
    }
    
    u_long mode = 1;
    ioctlsocket(m_socks5Socket, FIONBIO, &mode);
    
    m_httpSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_httpSocket == INVALID_SOCKET) {
        LOG_ERROR("Failed to create HTTP socket");
        closesocket(m_socks5Socket);
        WSACleanup();
        return false;
    }
    
    setsockopt(m_httpSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    
    serverAddr.sin_port = htons((u_short)m_httpPort);
    
    if (bind(m_httpSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        LOG_ERROR("Failed to bind HTTP socket");
        closesocket(m_httpSocket);
        closesocket(m_socks5Socket);
        WSACleanup();
        return false;
    }
    
    if (listen(m_httpSocket, SOMAXCONN) == SOCKET_ERROR) {
        LOG_ERROR("Failed to listen on HTTP socket");
        closesocket(m_httpSocket);
        closesocket(m_socks5Socket);
        WSACleanup();
        return false;
    }
    
    ioctlsocket(m_httpSocket, FIONBIO, &mode);
    
    m_isRunning = true;
    
    m_socks5Thread = CreateThread(NULL, 0, Socks5ListenerThread, this, 0, NULL);
    m_httpThread = CreateThread(NULL, 0, HttpListenerThread, this, 0, NULL);
    m_monitorThread = CreateThread(NULL, 0, MonitorThread, this, 0, NULL);
    
    char logMsg[256];
    sprintf_s(logMsg, "Proxy server started - SOCKS5 on port %d, HTTP on port %d", m_socks5Port, m_httpPort);
    LOG_INFO(logMsg);
    
    return true;
}

void ProxyServer::Stop() {
    if (!m_isRunning) {
        return;
    }
    
    m_isRunning = false;
    
    if (m_socks5Socket != INVALID_SOCKET) {
        closesocket(m_socks5Socket);
        m_socks5Socket = INVALID_SOCKET;
    }
    
    if (m_httpSocket != INVALID_SOCKET) {
        closesocket(m_httpSocket);
        m_httpSocket = INVALID_SOCKET;
    }
    
    if (m_socks5Thread) {
        WaitForSingleObject(m_socks5Thread, 5000);
        CloseHandle(m_socks5Thread);
        m_socks5Thread = NULL;
    }
    
    if (m_httpThread) {
        WaitForSingleObject(m_httpThread, 5000);
        CloseHandle(m_httpThread);
        m_httpThread = NULL;
    }
    
    if (m_monitorThread) {
        WaitForSingleObject(m_monitorThread, 5000);
        CloseHandle(m_monitorThread);
        m_monitorThread = NULL;
    }
    
    {
        std::lock_guard<std::mutex> lock(g_connectionMutex);
        for (auto& pair : g_connections) {
            ConnectionInfo* conn = pair.second;
            conn->isActive = false;
            if (conn->clientSocket != INVALID_SOCKET) {
                closesocket(conn->clientSocket);
            }
            if (conn->remoteSocket != INVALID_SOCKET) {
                closesocket(conn->remoteSocket);
            }
        }
        g_connections.clear();
    }
    
    WSACleanup();
    
    LOG_INFO("Proxy server stopped");
}

bool ProxyServer::IsRunning() const {
    return m_isRunning;
}

void ProxyServer::SetSocks5Port(int port) {
    m_socks5Port = port;
}

void ProxyServer::SetHttpPort(int port) {
    m_httpPort = port;
}

int ProxyServer::GetSocks5Port() const {
    return m_socks5Port;
}

int ProxyServer::GetHttpPort() const {
    return m_httpPort;
}
