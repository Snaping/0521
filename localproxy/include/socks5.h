#ifndef SOCKS5_H
#define SOCKS5_H

#include "common.h"

#define SOCKS5_VERSION 0x05

#define SOCKS5_AUTH_NONE 0x00
#define SOCKS5_AUTH_USERPASS 0x02
#define SOCKS5_AUTH_NONE_ACCEPTABLE 0xFF

#define SOCKS5_CMD_CONNECT 0x01
#define SOCKS5_CMD_BIND 0x02
#define SOCKS5_CMD_UDP 0x03

#define SOCKS5_ATYP_IPV4 0x01
#define SOCKS5_ATYP_DOMAIN 0x03
#define SOCKS5_ATYP_IPV6 0x04

#define SOCKS5_REP_SUCCESS 0x00
#define SOCKS5_REP_FAILURE 0x01
#define SOCKS5_REP_NOT_ALLOWED 0x02
#define SOCKS5_REP_NET_UNREACHABLE 0x03
#define SOCKS5_REP_HOST_UNREACHABLE 0x04
#define SOCKS5_REP_REFUSED 0x05
#define SOCKS5_REP_TTL_EXPIRED 0x06
#define SOCKS5_REP_CMD_NOT_SUPPORTED 0x07
#define SOCKS5_REP_ATYP_NOT_SUPPORTED 0x08

class Socks5Proxy {
public:
    static bool HandleHandshake(SOCKET clientSocket);
    static bool Authenticate(SOCKET clientSocket, ConnectionInfo* connInfo);
    static bool HandleRequest(SOCKET clientSocket, ConnectionInfo* connInfo);
    static void HandleConnection(SOCKET clientSocket);
    
private:
    static SOCKET ConnectToTarget(const char* host, int port);
    static void RelayTraffic(ConnectionInfo* connInfo);
};

#endif
