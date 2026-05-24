#include "httpproxy.h"
#include "auth.h"
#include "filter.h"
#include "traffic.h"
#include "logger.h"

bool HttpProxy::ParseRequest(const char* request, char* method, char* host, int* port, char* url) {
    const char* pos = strstr(request, " ");
    if (!pos) return false;
    
    int methodLen = (int)(pos - request);
    strncpy_s(method, 16, request, methodLen);
    method[methodLen] = '\0';
    
    pos++;
    const char* urlStart = pos;
    pos = strstr(pos, " ");
    if (!pos) return false;
    
    int urlLen = (int)(pos - urlStart);
    strncpy_s(url, 2048, urlStart, urlLen);
    url[urlLen] = '\0';
    
    *port = 80;
    host[0] = '\0';
    
    if (strcmp(method, "CONNECT") == 0) {
        char* colonPos = strchr(url, ':');
        if (colonPos) {
            int hostLen = (int)(colonPos - url);
            strncpy_s(host, 256, url, hostLen);
            host[hostLen] = '\0';
            *port = atoi(colonPos + 1);
        } else {
            strcpy_s(host, 256, url);
            *port = 443;
        }
    } else {
        if (strstr(url, "http://") == url) {
            char* hostStart = url + 7;
            char* hostEnd = strchr(hostStart, '/');
            char* colonPos = strchr(hostStart, ':');
            
            if (colonPos && (!hostEnd || colonPos < hostEnd)) {
                int hostLen = (int)(colonPos - hostStart);
                strncpy_s(host, 256, hostStart, hostLen);
                host[hostLen] = '\0';
                *port = atoi(colonPos + 1);
            } else if (hostEnd) {
                int hostLen = (int)(hostEnd - hostStart);
                strncpy_s(host, 256, hostStart, hostLen);
                host[hostLen] = '\0';
            } else {
                strcpy_s(host, 256, hostStart);
            }
        } else {
            const char* hostHeader = strstr(request, "Host: ");
            if (hostHeader) {
                hostHeader += 6;
                const char* hostEnd = strstr(hostHeader, "\r\n");
                if (hostEnd) {
                    int hostLen = (int)(hostEnd - hostHeader);
                    strncpy_s(host, 256, hostHeader, hostLen);
                    host[hostLen] = '\0';
                    
                    char* colonPos = strchr(host, ':');
                    if (colonPos) {
                        *colonPos = '\0';
                        *port = atoi(colonPos + 1);
                    }
                }
            }
        }
    }
    
    return (host[0] != '\0');
}

bool HttpProxy::Authenticate(const char* request) {
    if (!AuthManager::GetInstance().IsAuthEnabled()) {
        return true;
    }
    
    const char* authHeader = strstr(request, "Proxy-Authorization: Basic ");
    if (!authHeader) {
        return false;
    }
    
    authHeader += 27;
    const char* authEnd = strstr(authHeader, "\r\n");
    if (!authEnd) {
        return false;
    }
    
    char encoded[512];
    int len = (int)(authEnd - authHeader);
    strncpy_s(encoded, sizeof(encoded), authHeader, len);
    encoded[len] = '\0';
    
    char decoded[256];
    int decodedLen = 0;
    
    const char* base64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (int i = 0; i < len; i += 4) {
        unsigned char b[4];
        for (int j = 0; j < 4; j++) {
            b[j] = (unsigned char)(strchr(base64, encoded[i + j]) - base64);
        }
        decoded[decodedLen++] = (b[0] << 2) | (b[1] >> 4);
        decoded[decodedLen++] = (b[1] << 4) | (b[2] >> 2);
        decoded[decodedLen++] = (b[2] << 6) | b[3];
    }
    decoded[decodedLen] = '\0';
    
    char* colon = strchr(decoded, ':');
    if (!colon) {
        return false;
    }
    
    *colon = '\0';
    char* username = decoded;
    char* password = colon + 1;
    
    return AuthManager::GetInstance().ValidateCredentials(username, password);
}

SOCKET HttpProxy::ConnectToTarget(const char* host, int port) {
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

void HttpProxy::HandleConnectMethod(SOCKET clientSocket, const char* host, int port) {
    const char* response = "HTTP/1.1 200 Connection Established\r\n\r\n";
    send(clientSocket, response, (int)strlen(response), 0);
    
    char logMsg[256];
    sprintf_s(logMsg, "HTTP: HTTPS tunnel established to %s:%d", host, port);
    LOG_INFO(logMsg);
}

void HttpProxy::ModifyRequestHeader(char* request, const char* host, int port) {
    char url[2048];
    char method[16];
    char parsedHost[256];
    int parsedPort;
    
    if (ParseRequest(request, method, parsedHost, &parsedPort, url)) {
        char* httpPos = strstr(url, "http://");
        if (httpPos == url) {
            char* pathStart = strchr(url + 7, '/');
            if (pathStart) {
                char newRequest[4096];
                sprintf_s(newRequest, "%s %s HTTP/1.1\r\n", method, pathStart);
                
                char* headerStart = strstr(request, "\r\n");
                if (headerStart) {
                    strcat_s(newRequest, headerStart + 2);
                    strcpy_s(request, 4096, newRequest);
                }
            }
        }
    }
}

void HttpProxy::HandleOtherMethods(SOCKET clientSocket, const char* method, const char* host, int port, const char* request) {
    SOCKET remoteSocket = ConnectToTarget(host, port);
    if (remoteSocket == INVALID_SOCKET) {
        const char* response = "HTTP/1.1 502 Bad Gateway\r\n\r\n";
        send(clientSocket, response, (int)strlen(response), 0);
        return;
    }
    
    char modifiedRequest[4096];
    strcpy_s(modifiedRequest, request);
    ModifyRequestHeader(modifiedRequest, host, port);
    
    send(remoteSocket, modifiedRequest, (int)strlen(modifiedRequest), 0);
    
    char buffer[MAX_BUFFER_SIZE];
    fd_set readSet;
    timeval tv;
    
    while (true) {
        FD_ZERO(&readSet);
        FD_SET(clientSocket, &readSet);
        FD_SET(remoteSocket, &readSet);
        tv.tv_sec = 5;
        tv.tv_usec = 0;
        
        int result = select(0, &readSet, NULL, NULL, &tv);
        if (result <= 0) {
            break;
        }
        
        if (FD_ISSET(clientSocket, &readSet)) {
            int recvLen = recv(clientSocket, buffer, MAX_BUFFER_SIZE, 0);
            if (recvLen <= 0) break;
            send(remoteSocket, buffer, recvLen, 0);
        }
        
        if (FD_ISSET(remoteSocket, &readSet)) {
            int recvLen = recv(remoteSocket, buffer, MAX_BUFFER_SIZE, 0);
            if (recvLen <= 0) break;
            send(clientSocket, buffer, recvLen, 0);
        }
    }
    
    closesocket(remoteSocket);
}

void HttpProxy::RelayTraffic(ConnectionInfo* connInfo) {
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

void HttpProxy::HandleConnection(SOCKET clientSocket) {
    ConnectionInfo* connInfo = new ConnectionInfo();
    connInfo->id = ++g_connectionId;
    connInfo->clientSocket = clientSocket;
    connInfo->remoteSocket = INVALID_SOCKET;
    connInfo->type = PROXY_HTTP;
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
    
    char buffer[MAX_BUFFER_SIZE];
    int recvLen = recv(clientSocket, buffer, MAX_BUFFER_SIZE - 1, 0);
    
    if (recvLen <= 0) {
        goto cleanup;
    }
    
    buffer[recvLen] = '\0';
    
    if (!Authenticate(buffer)) {
        const char* response = "HTTP/1.1 407 Proxy Authentication Required\r\nProxy-Authenticate: Basic realm=\"Proxy\"\r\n\r\n";
        send(clientSocket, response, (int)strlen(response), 0);
        LOG_WARN("HTTP: Authentication required");
        goto cleanup;
    }
    
    connInfo->isAuthenticated = true;
    
    char method[16], host[256], url[2048];
    int port;
    
    if (!ParseRequest(buffer, method, host, &port, url)) {
        const char* response = "HTTP/1.1 400 Bad Request\r\n\r\n";
        send(clientSocket, response, (int)strlen(response), 0);
        goto cleanup;
    }
    
    strcpy_s(connInfo->targetHost, host);
    connInfo->targetPort = port;
    
    if (!FilterManager::GetInstance().IsAllowed(connInfo->clientIP, host)) {
        char logMsg[256];
        sprintf_s(logMsg, "HTTP: Connection to %s:%d blocked by filter", host, port);
        LOG_WARN(logMsg);
        
        const char* response = "HTTP/1.1 403 Forbidden\r\n\r\n";
        send(clientSocket, response, (int)strlen(response), 0);
        goto cleanup;
    }
    
    if (strcmp(method, "CONNECT") == 0) {
        connInfo->remoteSocket = ConnectToTarget(host, port);
        if (connInfo->remoteSocket == INVALID_SOCKET) {
            const char* response = "HTTP/1.1 502 Bad Gateway\r\n\r\n";
            send(clientSocket, response, (int)strlen(response), 0);
            goto cleanup;
        }
        
        HandleConnectMethod(clientSocket, host, port);
        RelayTraffic(connInfo);
    } else {
        HandleOtherMethods(clientSocket, method, host, port, buffer);
    }
    
    char logMsg[256];
    sprintf_s(logMsg, "HTTP: Connection closed %s:%d - Upload: %lld bytes, Download: %lld bytes", 
              host, port, connInfo->uploadBytes, connInfo->downloadBytes);
    LOG_INFO(logMsg);
    
cleanup:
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
