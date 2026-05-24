#include "../include/NetworkManager.h"
#include <iostream>
#include <sstream>
#include <iphlpapi.h>
#pragma comment(lib, "iphlpapi.lib")

NetworkManager::NetworkManager()
    : m_multicastSocket(INVALID_SOCKET)
    , m_tcpServerSocket(INVALID_SOCKET)
    , m_running(false) {
}

NetworkManager::~NetworkManager() {
    Shutdown();
}

std::vector<std::string> NetworkManager::GetLocalIpAddresses() {
    std::vector<std::string> ips;
    ULONG bufSize = 0;
    GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_PREFIX, NULL, NULL, &bufSize);
    
    PIP_ADAPTER_ADDRESSES pAddresses = (PIP_ADAPTER_ADDRESSES)malloc(bufSize);
    if (pAddresses == NULL) return ips;

    if (GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_PREFIX, NULL, pAddresses, &bufSize) == NO_ERROR) {
        PIP_ADAPTER_ADDRESSES pCurrAddresses = pAddresses;
        while (pCurrAddresses) {
            if (pCurrAddresses->OperStatus == IfOperStatusUp && 
                pCurrAddresses->IfType != IF_TYPE_SOFTWARE_LOOPBACK) {
                
                PIP_ADAPTER_UNICAST_ADDRESS pUnicast = pCurrAddresses->FirstUnicastAddress;
                while (pUnicast) {
                    sockaddr_in* sockAddr = (sockaddr_in*)pUnicast->Address.lpSockaddr;
                    if (sockAddr && sockAddr->sin_family == AF_INET) {
                        char ipStr[INET_ADDRSTRLEN];
                        inet_ntop(AF_INET, &(sockAddr->sin_addr), ipStr, INET_ADDRSTRLEN);
                        
                        std::string ip(ipStr);
                        if (ip != "127.0.0.1" && ip.substr(0, 3) != "169") {
                            ips.push_back(ip);
                        }
                    }
                    pUnicast = pUnicast->Next;
                }
            }
            pCurrAddresses = pCurrAddresses->Next;
        }
    }
    
    free(pAddresses);
    return ips;
}

bool NetworkManager::Initialize() {
    m_localIps = GetLocalIpAddresses();
    return true;
}

void NetworkManager::Shutdown() {
    m_running = false;

    StopMulticastListener();
    StopTcpServer();

    std::lock_guard<std::mutex> lock(m_socketMutex);
    for (auto& pair : m_peerSockets) {
        if (pair.second != INVALID_SOCKET) {
            closesocket(pair.second);
        }
    }
    m_peerSockets.clear();

    for (auto& pair : m_peerThreads) {
        if (pair.second.joinable()) {
            pair.second.join();
        }
    }
    m_peerThreads.clear();
}

bool NetworkManager::StartMulticastListener() {
    m_multicastSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_multicastSocket == INVALID_SOCKET) {
        return false;
    }

    BOOL reuse = TRUE;
    if (setsockopt(m_multicastSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) == SOCKET_ERROR) {
        closesocket(m_multicastSocket);
        return false;
    }

    sockaddr_in localAddr;
    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(MULTICAST_PORT);
    localAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(m_multicastSocket, (sockaddr*)&localAddr, sizeof(localAddr)) == SOCKET_ERROR) {
        closesocket(m_multicastSocket);
        return false;
    }

    if (m_localIps.empty()) {
        m_localIps = GetLocalIpAddresses();
    }

    for (const std::string& ip : m_localIps) {
        ip_mreq mreq;
        mreq.imr_multiaddr.s_addr = inet_addr(MULTICAST_GROUP);
        mreq.imr_interface.s_addr = inet_addr(ip.c_str());

        if (setsockopt(m_multicastSocket, IPPROTO_IP, IP_ADD_MEMBERSHIP, (char*)&mreq, sizeof(mreq)) == SOCKET_ERROR) {
        }
    }

    m_running = true;
    m_multicastThread = std::thread(&NetworkManager::MulticastListenerThread, this);

    return true;
}

void NetworkManager::StopMulticastListener() {
    if (m_multicastSocket != INVALID_SOCKET) {
        closesocket(m_multicastSocket);
        m_multicastSocket = INVALID_SOCKET;
    }

    if (m_multicastThread.joinable()) {
        m_multicastThread.join();
    }
}

bool NetworkManager::StartTcpServer() {
    m_tcpServerSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (m_tcpServerSocket == INVALID_SOCKET) {
        return false;
    }

    BOOL reuse = TRUE;
    setsockopt(m_tcpServerSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(TCP_PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(m_tcpServerSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(m_tcpServerSocket);
        return false;
    }

    if (listen(m_tcpServerSocket, 10) == SOCKET_ERROR) {
        closesocket(m_tcpServerSocket);
        return false;
    }

    m_tcpServerThread = std::thread(&NetworkManager::TcpServerThread, this);

    return true;
}

void NetworkManager::StopTcpServer() {
    if (m_tcpServerSocket != INVALID_SOCKET) {
        closesocket(m_tcpServerSocket);
        m_tcpServerSocket = INVALID_SOCKET;
    }

    if (m_tcpServerThread.joinable()) {
        m_tcpServerThread.join();
    }
}

void NetworkManager::SendMulticastOnline(const std::string& username) {
    if (m_localIps.empty()) {
        m_localIps = GetLocalIpAddresses();
    }

    for (const std::string& localIp : m_localIps) {
        SOCKET sendSock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sendSock == INVALID_SOCKET) continue;

        int ttl = 8;
        setsockopt(sendSock, IPPROTO_IP, IP_MULTICAST_TTL, (char*)&ttl, sizeof(ttl));

        sockaddr_in localAddr;
        localAddr.sin_family = AF_INET;
        localAddr.sin_port = 0;
        localAddr.sin_addr.s_addr = inet_addr(localIp.c_str());
        
        if (bind(sendSock, (sockaddr*)&localAddr, sizeof(localAddr)) == SOCKET_ERROR) {
            closesocket(sendSock);
            continue;
        }

        sockaddr_in multicastAddr;
        multicastAddr.sin_family = AF_INET;
        multicastAddr.sin_port = htons(MULTICAST_PORT);
        multicastAddr.sin_addr.s_addr = inet_addr(MULTICAST_GROUP);

        std::string message = "ONLINE|" + username;
        sendto(sendSock, message.c_str(), message.length(), 0, (sockaddr*)&multicastAddr, sizeof(multicastAddr));

        closesocket(sendSock);
    }
}

void NetworkManager::SendMulticastOffline(const std::string& username) {
    if (m_localIps.empty()) {
        m_localIps = GetLocalIpAddresses();
    }

    for (const std::string& localIp : m_localIps) {
        SOCKET sendSock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sendSock == INVALID_SOCKET) continue;

        int ttl = 8;
        setsockopt(sendSock, IPPROTO_IP, IP_MULTICAST_TTL, (char*)&ttl, sizeof(ttl));

        sockaddr_in localAddr;
        localAddr.sin_family = AF_INET;
        localAddr.sin_port = 0;
        localAddr.sin_addr.s_addr = inet_addr(localIp.c_str());
        
        if (bind(sendSock, (sockaddr*)&localAddr, sizeof(localAddr)) == SOCKET_ERROR) {
            closesocket(sendSock);
            continue;
        }

        sockaddr_in multicastAddr;
        multicastAddr.sin_family = AF_INET;
        multicastAddr.sin_port = htons(MULTICAST_PORT);
        multicastAddr.sin_addr.s_addr = inet_addr(MULTICAST_GROUP);

        std::string message = "OFFLINE|" + username;
        sendto(sendSock, message.c_str(), message.length(), 0, (sockaddr*)&multicastAddr, sizeof(multicastAddr));

        closesocket(sendSock);
    }
}

bool NetworkManager::ConnectToPeer(const std::string& ip, int port) {
    std::lock_guard<std::mutex> lock(m_socketMutex);
    if (m_peerSockets.find(ip) != m_peerSockets.end() && m_peerSockets[ip] != INVALID_SOCKET) {
        return true;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        return false;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(clientSocket);
        return false;
    }

    m_peerSockets[ip] = clientSocket;
    m_peerThreads[ip] = std::thread(&NetworkManager::TcpClientThread, this, ip, clientSocket);

    return true;
}

void NetworkManager::SendTcpMessage(const std::string& ip, const std::string& message) {
    std::lock_guard<std::mutex> lock(m_socketMutex);
    auto it = m_peerSockets.find(ip);
    if (it != m_peerSockets.end() && it->second != INVALID_SOCKET) {
        std::string msgWithLen = std::to_string(message.length()) + "|" + message;
        send(it->second, msgWithLen.c_str(), msgWithLen.length(), 0);
    }
}

void NetworkManager::DisconnectPeer(const std::string& ip) {
    std::lock_guard<std::mutex> lock(m_socketMutex);
    auto it = m_peerSockets.find(ip);
    if (it != m_peerSockets.end()) {
        if (it->second != INVALID_SOCKET) {
            closesocket(it->second);
        }
        m_peerSockets.erase(it);
    }

    auto threadIt = m_peerThreads.find(ip);
    if (threadIt != m_peerThreads.end()) {
        if (threadIt->second.joinable()) {
            threadIt->second.join();
        }
        m_peerThreads.erase(threadIt);
    }
}

void NetworkManager::SetOnUserOnline(std::function<void(const UserInfo&)> callback) {
    m_onUserOnline = callback;
}

void NetworkManager::SetOnUserOffline(std::function<void(const std::string&)> callback) {
    m_onUserOffline = callback;
}

void NetworkManager::SetOnMessageReceived(std::function<void(const std::string&, const std::string&)> callback) {
    m_onMessageReceived = callback;
}

void NetworkManager::SetOnFileDataReceived(std::function<void(const std::string&, const char*, int)> callback) {
    m_onFileDataReceived = callback;
}

void NetworkManager::MulticastListenerThread() {
    char buffer[MAX_BUFFER];
    sockaddr_in senderAddr;
    int senderLen = sizeof(senderAddr);

    while (m_running) {
        int bytesRead = recvfrom(m_multicastSocket, buffer, MAX_BUFFER - 1, 0, (sockaddr*)&senderAddr, &senderLen);
        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            std::string message(buffer);

            size_t pos = message.find('|');
            if (pos != std::string::npos) {
                std::string type = message.substr(0, pos);
                std::string content = message.substr(pos + 1);

                if (type == "ONLINE" && m_onUserOnline) {
                    UserInfo user;
                    user.username = content;
                    user.ip = inet_ntoa(senderAddr.sin_addr);
                    user.port = TCP_PORT;
                    user.online = true;
                    GetSystemTimeAsFileTime(&user.lastSeen);
                    m_onUserOnline(user);
                } else if (type == "OFFLINE" && m_onUserOffline) {
                    m_onUserOffline(content);
                }
            }
        }
    }
}

void NetworkManager::TcpServerThread() {
    while (m_running) {
        sockaddr_in clientAddr;
        int clientLen = sizeof(clientAddr);
        SOCKET clientSocket = accept(m_tcpServerSocket, (sockaddr*)&clientAddr, &clientLen);

        if (clientSocket != INVALID_SOCKET && m_running) {
            std::string clientIp = inet_ntoa(clientAddr.sin_addr);
            std::lock_guard<std::mutex> lock(m_socketMutex);
            m_peerSockets[clientIp] = clientSocket;
            m_peerThreads[clientIp] = std::thread(&NetworkManager::TcpClientThread, this, clientIp, clientSocket);
        }
    }
}

void NetworkManager::TcpClientThread(const std::string& ip, SOCKET socket) {
    char buffer[MAX_BUFFER];
    std::string remaining;

    while (m_running) {
        int bytesRead = recv(socket, buffer, MAX_BUFFER - 1, 0);
        if (bytesRead <= 0) break;

        buffer[bytesRead] = '\0';
        remaining += buffer;

        size_t pos;
        while ((pos = remaining.find('|')) != std::string::npos) {
            int len = std::stoi(remaining.substr(0, pos));
            if (remaining.length() >= pos + 1 + len) {
                std::string message = remaining.substr(pos + 1, len);
                remaining = remaining.substr(pos + 1 + len);

                if (m_onMessageReceived) {
                    m_onMessageReceived(ip, message);
                }
            } else {
                break;
            }
        }
    }

    closesocket(socket);
    std::lock_guard<std::mutex> lock(m_socketMutex);
    m_peerSockets[ip] = INVALID_SOCKET;
}
