#ifndef HTTPPROXY_H
#define HTTPPROXY_H

#include "common.h"

class HttpProxy {
public:
    static void HandleConnection(SOCKET clientSocket);
    
private:
    static bool ParseRequest(const char* request, char* method, char* host, int* port, char* url);
    static bool Authenticate(const char* request);
    static SOCKET ConnectToTarget(const char* host, int port);
    static void HandleConnectMethod(SOCKET clientSocket, const char* host, int port);
    static void HandleOtherMethods(SOCKET clientSocket, const char* method, const char* host, int port, const char* request);
    static void RelayTraffic(ConnectionInfo* connInfo);
    static void ModifyRequestHeader(char* request, const char* host, int port);
};

#endif
