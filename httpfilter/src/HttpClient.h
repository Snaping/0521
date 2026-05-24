#pragma once
#include "Common.h"
#include <winsock2.h>

class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    bool connect(const std::string& host, uint16_t port);
    void disconnect();
    bool isConnected() const { return m_connected; }

    bool send(const std::string& data);
    std::string receive();
    std::string receiveAll();

    SOCKET getSocket() const { return m_socket; }
    void setSocket(SOCKET sock) { m_socket = sock; m_connected = (sock != INVALID_SOCKET); }

private:
    SOCKET m_socket;
    bool m_connected;
    std::string m_host;
    uint16_t m_port;
};
