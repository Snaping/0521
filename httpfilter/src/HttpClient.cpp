#include "HttpClient.h"
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")

HttpClient::HttpClient() : m_socket(INVALID_SOCKET), m_connected(false), m_port(0) {
}

HttpClient::~HttpClient() {
    disconnect();
}

bool HttpClient::connect(const std::string& host, uint16_t port) {
    disconnect();

    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET) {
        return false;
    }

    hostent* hostInfo = gethostbyname(host.c_str());
    if (!hostInfo) {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
        return false;
    }

    sockaddr_in serverAddr = {0};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    memcpy(&serverAddr.sin_addr, hostInfo->h_addr_list[0], hostInfo->h_length);

    if (::connect(m_socket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
        return false;
    }

    u_long mode = 1;
    ioctlsocket(m_socket, FIONBIO, &mode);

    m_connected = true;
    m_host = host;
    m_port = port;
    return true;
}

void HttpClient::disconnect() {
    if (m_socket != INVALID_SOCKET) {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
    m_connected = false;
}

bool HttpClient::send(const std::string& data) {
    if (!m_connected || m_socket == INVALID_SOCKET) return false;

    int totalSent = 0;
    int remaining = (int)data.size();
    const char* ptr = data.c_str();

    while (remaining > 0) {
        fd_set writeSet;
        FD_ZERO(&writeSet);
        FD_SET(m_socket, &writeSet);

        timeval timeout = {5, 0};
        int result = select(0, NULL, &writeSet, NULL, &timeout);
        if (result <= 0) return false;

        int sent = ::send(m_socket, ptr + totalSent, remaining, 0);
        if (sent == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error != WSAEWOULDBLOCK) return false;
            continue;
        }
        totalSent += sent;
        remaining -= sent;
    }

    return true;
}

std::string HttpClient::receive() {
    if (!m_connected || m_socket == INVALID_SOCKET) return "";

    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(m_socket, &readSet);

    timeval timeout = {0, 100000};
    int result = select(0, &readSet, NULL, NULL, &timeout);
    if (result <= 0) return "";

    char buffer[8192];
    int received = recv(m_socket, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) return "";

    return std::string(buffer, received);
}

std::string HttpClient::receiveAll() {
    std::string result;
    std::string chunk;

    do {
        chunk = receive();
        if (!chunk.empty()) {
            result += chunk;
        }
        Sleep(10);
    } while (!chunk.empty() || result.empty());

    return result;
}
