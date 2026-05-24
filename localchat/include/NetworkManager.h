#pragma once
#include "Common.h"

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();

    bool Initialize();
    void Shutdown();

    bool StartMulticastListener();
    void StopMulticastListener();

    bool StartTcpServer();
    void StopTcpServer();

    void SendMulticastOnline(const std::string& username);
    void SendMulticastOffline(const std::string& username);

    bool ConnectToPeer(const std::string& ip, int port);
    void SendTcpMessage(const std::string& ip, const std::string& message);
    void DisconnectPeer(const std::string& ip);

    void SetOnUserOnline(std::function<void(const UserInfo&)> callback);
    void SetOnUserOffline(std::function<void(const std::string&)> callback);
    void SetOnMessageReceived(std::function<void(const std::string&, const std::string&)> callback);
    void SetOnFileDataReceived(std::function<void(const std::string&, const char*, int)> callback);

private:
    void MulticastListenerThread();
    void TcpServerThread();
    void TcpClientThread(const std::string& ip, SOCKET socket);
    std::vector<std::string> GetLocalIpAddresses();

    SOCKET m_multicastSocket;
    SOCKET m_tcpServerSocket;
    std::thread m_multicastThread;
    std::thread m_tcpServerThread;
    std::map<std::string, SOCKET> m_peerSockets;
    std::map<std::string, std::thread> m_peerThreads;
    std::mutex m_socketMutex;
    bool m_running;
    std::vector<std::string> m_localIps;

    std::function<void(const UserInfo&)> m_onUserOnline;
    std::function<void(const std::string&)> m_onUserOffline;
    std::function<void(const std::string&, const std::string&)> m_onMessageReceived;
    std::function<void(const std::string&, const char*, int)> m_onFileDataReceived;
};
