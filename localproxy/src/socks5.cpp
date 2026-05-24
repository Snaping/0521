#include "socks5.h"
#include "auth.h"
#include "filter.h"
#include "traffic.h"
#include "logger.h"

bool Socks5Proxy::HandleHandshake(SOCKET clientSocket) {
    unsigned char buffer[256];
    
    int recvLen = recv(clientSocket, (char*)buffer, 2, 0);
    if (recvLen < 2) {
        return false;
    }
    
    if (buffer[0] != SOCKS5_VERSION) {
        return false;
    }
    
    int nMethods = buffer[1];
    recvLen = recv(clientSocket, (char*)(buffer + 2), nMethods, 0);
    if (recvLen < nMethods) {
        return false;
    }
    
    unsigned char authMethod = SOCKS5_AUTH_NONE;
    
    if (AuthManager::GetInstance().IsAuthEnabled()) {
        bool foundUserPass = false;
        for (int i = 0; i < nMethods; i++) {
            if (buffer[2 + i] == SOCKS5_AUTH_USERPASS) {
                foundUserPass = true;
                break;
            }
        }
        authMethod = foundUserPass ? SOCKS5_AUTH_USERPASS : SOCKS5_AUTH_NONE_ACCEPTABLE;
    } else {
        bool foundNone = false;
        for (int i = 0; i < nMethods; i++) {
            if (buffer[2 + i] == SOCKS5_AUTH_NONE) {
                foundNone = true;
                break;
            }
        }
        authMethod = foundNone ? SOCKS5_AUTH_NONE : SOCKS5_AUTH_NONE_ACCEPTABLE;
    }
    
    unsigned char response[2] = {SOCKS5_VERSION, authMethod};
    send(clientSocket, (char*)response, 2, 0);
    
    return authMethod != SOCKS5_AUTH_NONE_ACCEPTABLE;
}

bool Socks5Proxy::Authenticate(SOCKET clientSocket, ConnectionInfo* connInfo) {
    if (!AuthManager::GetInstance().IsAuthEnabled()) {
        connInfo->isAuthenticated = true;
        return true;
    }
    
    unsigned char buffer[256];
    int recvLen = recv(clientSocket, (char*)buffer, 2, 0);
    if (recvLen < 2) {
        return false;
    }
    
    if (buffer[0] != 0x01) {
        return false;
    }
    
    int usernameLen = buffer[1];
    recvLen = recv(clientSocket, (char*)(buffer + 2), usernameLen + 1, 0);
    if (recvLen < usernameLen + 1) {
        return false;
    }
    
    char username[64];
    memcpy(username, buffer + 2, usernameLen);
    username[usernameLen] = '\0';
    
    int passwordLen = buffer[2 + usernameLen];
    recvLen = recv(clientSocket, (char*)(buffer + 3 + usernameLen), passwordLen, 0);
    if (recvLen < passwordLen) {
        return false;
    }
    
    char password[64];
    memcpy(password, buffer + 3 + usernameLen, passwordLen);
    password[passwordLen] = '\0';
    
    bool success = AuthManager::GetInstance().ValidateCredentials(username, password);
    
    unsigned char response[2] = {0x01, (unsigned char)(success ? 0x00 : 0x01)};
    send(clientSocket, (char*)response, 2, 0);
    
    connInfo->isAuthenticated = success;
    
    if (success) {
        char logMsg[256];
        sprintf_s(logMsg, "SOCKS5: User %s authenticated successfully from %s", username, connInfo->clientIP);
        LOG_INFO(logMsg);
    } else {
        char logMsg[256];
        sprintf_s(logMsg, "SOCKS5: Authentication failed for user %s from %s", username, connInfo->clientIP);
        LOG_WARN(logMsg);
    }
    
    return success;
}

SOCKET Socks5Proxy::ConnectToTarget(const char* host, int port) {
    SOCKET targetSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (targetSocket == INVALID_SOCKET) {
        return INVALID_SOCKET;
    }
    
    hostent* he = gethostbyname(host);
    if (!he) {
        closesocket(targetSocket);
        return INVALID_SOCKET;
    }
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons((u_short)port);
    serverAddr.sin_addr = *(in_addr*)he->h_addr;
    
    if (connect(targetSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(targetSocket);
        return INVALID_SOCKET;
    }
    
    return targetSocket;
}

bool Socks5Proxy::HandleRequest(SOCKET clientSocket, ConnectionInfo* connInfo) {
    unsigned char buffer[256];
    
    int recvLen = recv(clientSocket, (char*)buffer, 4, 0);
    if (recvLen < 4) {
        return false;
    }
    
    if (buffer[0] != SOCKS5_VERSION) {
        return false;
    }
    
    unsigned char cmd = buffer[1];
    unsigned char atyp = buffer[3];
    
    if (cmd != SOCKS5_CMD_CONNECT) {
        unsigned char response[] = {SOCKS5_VERSION, SOCKS5_REP_CMD_NOT_SUPPORTED, 0x00, SOCKS5_ATYP_IPV4, 0, 0, 0, 0, 0, 0};
        send(clientSocket, (char*)response, sizeof(response), 0);
        return false;
    }
    
    char targetHost[256] = {0};
    int targetPort = 0;
    
    if (atyp == SOCKS5_ATYP_IPV4) {
        recvLen = recv(clientSocket, (char*)(buffer + 4), 6, 0);
        if (recvLen < 6) {
            return false;
        }
        in_addr addr;
        memcpy(&addr, buffer + 4, 4);
        strcpy_s(targetHost, inet_ntoa(addr));
        targetPort = (buffer[8] << 8) | buffer[9];
    } else if (atyp == SOCKS5_ATYP_DOMAIN) {
        recvLen = recv(clientSocket, (char*)(buffer + 4), 1, 0);
        if (recvLen < 1) {
            return false;
        }
        int domainLen = buffer[4];
        recvLen = recv(clientSocket, (char*)(buffer + 5), domainLen + 2, 0);
        if (recvLen < domainLen + 2) {
            return false;
        }
        memcpy(targetHost, buffer + 5, domainLen);
        targetHost[domainLen] = '\0';
        targetPort = (buffer[5 + domainLen] << 8) | buffer[6 + domainLen];
    } else {
        unsigned char response[] = {SOCKS5_VERSION, SOCKS5_REP_ATYP_NOT_SUPPORTED, 0x00, SOCKS5_ATYP_IPV4, 0, 0, 0, 0, 0, 0};
        send(clientSocket, (char*)response, sizeof(response), 0);
        return false;
    }
    
    strcpy_s(connInfo->targetHost, targetHost);
    connInfo->targetPort = targetPort;
    
    if (!FilterManager::GetInstance().IsAllowed(connInfo->clientIP, targetHost)) {
        char logMsg[256];
        sprintf_s(logMsg, "SOCKS5: Connection to %s:%d blocked by filter", targetHost, targetPort);
        LOG_WARN(logMsg);
        
        unsigned char response[] = {SOCKS5_VERSION, SOCKS5_REP_NOT_ALLOWED, 0x00, SOCKS5_ATYP_IPV4, 0, 0, 0, 0, 0, 0};
        send(clientSocket, (char*)response, sizeof(response), 0);
        return false;
    }
    
    SOCKET remoteSocket = ConnectToTarget(targetHost, targetPort);
    if (remoteSocket == INVALID_SOCKET) {
        unsigned char response[] = {SOCKS5_VERSION, SOCKS5_REP_HOST_UNREACHABLE, 0x00, SOCKS5_ATYP_IPV4, 0, 0, 0, 0, 0, 0};
        send(clientSocket, (char*)response, sizeof(response), 0);
        return false;
    }
    
    connInfo->remoteSocket = remoteSocket;
    
    sockaddr_in localAddr;
    int addrLen = sizeof(localAddr);
    getsockname(clientSocket, (sockaddr*)&localAddr, &addrLen);
    
    unsigned char response[10] = {SOCKS5_VERSION, SOCKS5_REP_SUCCESS, 0x00, SOCKS5_ATYP_IPV4};
    memcpy(response + 4, &localAddr.sin_addr, 4);
    memcpy(response + 8, &localAddr.sin_port, 2);
    send(clientSocket, (char*)response, 10, 0);
    
    char logMsg[256];
    sprintf_s(logMsg, "SOCKS5: Connected to %s:%d from %s", targetHost, targetPort, connInfo->clientIP);
    LOG_INFO(logMsg);
    
    return true;
}

void Socks5Proxy::RelayTraffic(ConnectionInfo* connInfo) {
    fd_set readSet;
    timeval tv;
    char buffer[MAX_BUFFER_SIZE];
    
    while (connInfo->isActive) {
        FD_ZERO(&readSet);
        FD_SET(connInfo->clientSocket, &readSet);
        FD_SET(connInfo->remoteSocket, &readSet);
        tv.tv_sec = 1;
        tv.tv_usec = 0;
        
        int result = select(0, &readSet, NULL, NULL, &tv);
        if (result == SOCKET_ERROR) {
            break;
        }
        
        if (FD_ISSET(connInfo->clientSocket, &readSet)) {
            int recvLen = recv(connInfo->clientSocket, buffer, MAX_BUFFER_SIZE, 0);
            if (recvLen <= 0) {
                break;
            }
            
            if (!TrafficManager::GetInstance().AllowUpload(recvLen)) {
                Sleep(10);
            }
            
            int sentLen = send(connInfo->remoteSocket, buffer, recvLen, 0);
            if (sentLen <= 0) {
                break;
            }
            
            connInfo->uploadBytes += sentLen;
            TrafficManager::GetInstance().AddUploadBytes(sentLen);
        }
        
        if (FD_ISSET(connInfo->remoteSocket, &readSet)) {
            int recvLen = recv(connInfo->remoteSocket, buffer, MAX_BUFFER_SIZE, 0);
            if (recvLen <= 0) {
                break;
            }
            
            if (!TrafficManager::GetInstance().AllowDownload(recvLen)) {
                Sleep(10);
            }
            
            int sentLen = send(connInfo->clientSocket, buffer, recvLen, 0);
            if (sentLen <= 0) {
                break;
            }
            
            connInfo->downloadBytes += sentLen;
            TrafficManager::GetInstance().AddDownloadBytes(sentLen);
        }
    }
}

void Socks5Proxy::HandleConnection(SOCKET clientSocket) {
    ConnectionInfo* connInfo = new ConnectionInfo();
    connInfo->id = ++g_connectionId;
    connInfo->clientSocket = clientSocket;
    connInfo->remoteSocket = INVALID_SOCKET;
    connInfo->type = PROXY_SOCKS5;
    connInfo->isAuthenticated = false;
    connInfo->uploadBytes = 0;
    connInfo->downloadBytes = 0;
    connInfo->startTime = time(NULL);
    connInfo->isActive = true;
    
    sockaddr_in clientAddr;
    int addrLen = sizeof(clientAddr);
    getpeername(clientSocket, (sockaddr*)&clientAddr, &addrLen);
    strcpy_s(connInfo->clientIP, inet_ntoa(clientAddr.sin_addr));
    
    {
        std::lock_guard<std::mutex> lock(g_connectionMutex);
        g_connections[connInfo->id] = connInfo;
    }
    
    if (g_mainWnd) {
        PostMessage(g_mainWnd, WM_UPDATE_CONNECTIONS, 0, 0);
    }
    
    bool success = HandleHandshake(clientSocket);
    
    if (success) {
        success = Authenticate(clientSocket, connInfo);
    }
    
    if (success) {
        success = HandleRequest(clientSocket, connInfo);
    }
    
    if (success) {
        RelayTraffic(connInfo);
    }
    
    char logMsg[256];
    sprintf_s(logMsg, "SOCKS5: Connection closed %s:%d - Upload: %lld bytes, Download: %lld bytes", 
              connInfo->targetHost, connInfo->targetPort, connInfo->uploadBytes, connInfo->downloadBytes);
    LOG_INFO(logMsg);
    
    if (connInfo->remoteSocket != INVALID_SOCKET) {
        closesocket(connInfo->remoteSocket);
    }
    closesocket(connInfo->clientSocket);
    
    {
        std::lock_guard<std::mutex> lock(g_connectionMutex);
        g_connections.erase(connInfo->id);
    }
    
    delete connInfo;
    
    if (g_mainWnd) {
        PostMessage(g_mainWnd, WM_UPDATE_CONNECTIONS, 0, 0);
    }
}
