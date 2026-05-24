#include "ProxyServer.h"
#include "HttpParser.h"
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")

ProxyServer::ProxyServer() : m_serverSocket(INVALID_SOCKET), m_port(PROXY_PORT), m_running(false), m_transactionId(0) {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
}

ProxyServer::~ProxyServer() {
    stop();
    WSACleanup();
}

bool ProxyServer::start(uint16_t port) {
    if (m_running) return false;

    m_port = port;
    m_serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_serverSocket == INVALID_SOCKET) {
        return false;
    }

    int opt = 1;
    setsockopt(m_serverSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in serverAddr = {0};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serverAddr.sin_port = htons(port);

    if (bind(m_serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(m_serverSocket);
        m_serverSocket = INVALID_SOCKET;
        return false;
    }

    if (listen(m_serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(m_serverSocket);
        m_serverSocket = INVALID_SOCKET;
        return false;
    }

    m_running = true;
    m_acceptThread = std::thread(&ProxyServer::acceptLoop, this);
    return true;
}

void ProxyServer::stop() {
    if (!m_running) return;

    m_running = false;
    if (m_serverSocket != INVALID_SOCKET) {
        closesocket(m_serverSocket);
        m_serverSocket = INVALID_SOCKET;
    }

    if (m_acceptThread.joinable()) {
        m_acceptThread.join();
    }

    for (auto& t : m_clientThreads) {
        if (t.joinable()) {
            t.join();
        }
    }
    m_clientThreads.clear();
}

void ProxyServer::acceptLoop() {
    while (m_running) {
        sockaddr_in clientAddr;
        int addrLen = sizeof(clientAddr);

        SOCKET clientSocket = accept(m_serverSocket, (sockaddr*)&clientAddr, &addrLen);
        if (clientSocket == INVALID_SOCKET) {
            if (!m_running) break;
            continue;
        }

        u_long mode = 1;
        ioctlsocket(clientSocket, FIONBIO, &mode);

        m_clientThreads.emplace_back(&ProxyServer::handleClient, this, clientSocket);
    }
}

void ProxyServer::handleClient(SOCKET clientSocket) {
    std::string requestData;
    if (!receiveData(clientSocket, requestData, 5000)) {
        closesocket(clientSocket);
        return;
    }

    if (requestData.empty()) {
        closesocket(clientSocket);
        return;
    }

    if (requestData.substr(0, 7) == "CONNECT") {
        handleHttpConnect(clientSocket, requestData);
    } else {
        handleHttpRequest(clientSocket, requestData, false);
    }

    closesocket(clientSocket);
}

void ProxyServer::handleHttpConnect(SOCKET clientSocket, const std::string& requestData) {
    size_t space1 = requestData.find(' ');
    size_t space2 = requestData.find(' ', space1 + 1);
    if (space1 == std::string::npos || space2 == std::string::npos) {
        closesocket(clientSocket);
        return;
    }

    std::string hostPort = requestData.substr(space1 + 1, space2 - space1 - 1);
    size_t colonPos = hostPort.find(':');
    std::string host = hostPort.substr(0, colonPos);
    uint16_t port = 443;
    if (colonPos != std::string::npos) {
        port = (uint16_t)std::stoi(hostPort.substr(colonPos + 1));
    }

    HttpTransaction connectTx;
    connectTx.id = nextTransactionId();
    connectTx.request.id = connectTx.id;
    connectTx.request.isHttps = true;
    connectTx.request.method = "CONNECT";
    connectTx.request.url = host + ":" + std::to_string(port);
    connectTx.request.host = host;
    connectTx.request.port = port;
    connectTx.request.path = host;
    connectTx.request.protocol = "HTTP/1.1";
    connectTx.request.raw = requestData;
    GetSystemTime(&connectTx.request.startTime);

    const char* response = "HTTP/1.1 200 Connection Established\r\n\r\n";
    sendData(clientSocket, std::string(response));

    connectTx.hasResponse = true;
    connectTx.response.id = connectTx.id;
    connectTx.response.requestId = connectTx.id;
    connectTx.response.statusCode = 200;
    connectTx.response.statusText = "Connection Established";
    connectTx.response.protocol = "HTTP/1.1";
    connectTx.response.raw = response;
    GetSystemTime(&connectTx.response.endTime);
    addTransaction(connectTx);

    HttpClient serverClient;
    if (!serverClient.connect(host, port)) {
        return;
    }

    SOCKET serverSocket = serverClient.getSocket();
    fd_set readSet;
    char buffer[16384];
    int idleCount = 0;

    std::string clientBuffer;
    std::string serverBuffer;

    while (m_running && idleCount < 50) {
        FD_ZERO(&readSet);
        FD_SET(clientSocket, &readSet);
        FD_SET(serverSocket, &readSet);

        timeval timeout = {0, 100000};
        int result = select(0, &readSet, NULL, NULL, &timeout);
        if (result <= 0) {
            idleCount++;
            continue;
        }
        idleCount = 0;

        if (FD_ISSET(clientSocket, &readSet)) {
            int received = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
            if (received <= 0) break;

            send(serverSocket, buffer, received, 0);
        }

        if (FD_ISSET(serverSocket, &readSet)) {
            int received = recv(serverSocket, buffer, sizeof(buffer) - 1, 0);
            if (received <= 0) break;

            send(clientSocket, buffer, received, 0);
        }
    }
}

void ProxyServer::handleHttpRequest(SOCKET clientSocket, const std::string& requestData, bool isHttps) {
    HttpRequest request;
    request.isHttps = isHttps;
    GetSystemTime(&request.startTime);

    if (!HttpParser::parseRequest(requestData, request)) {
        return;
    }

    HttpParser::removeHeader(request.headers, "Proxy-Connection");
    HttpParser::setHeader(request.headers, "Connection", "close");

    HttpClient client;
    if (!client.connect(request.host, request.port)) {
        std::string errorResponse = "HTTP/1.1 502 Bad Gateway\r\nContent-Length: 0\r\n\r\n";
        sendData(clientSocket, errorResponse);
        return;
    }

    std::string requestStr = HttpParser::buildRequest(request);
    if (!client.send(requestStr)) {
        std::string errorResponse = "HTTP/1.1 502 Bad Gateway\r\nContent-Length: 0\r\n\r\n";
        sendData(clientSocket, errorResponse);
        return;
    }

    std::string responseData = client.receiveAll();
    client.disconnect();

    if (!sendData(clientSocket, responseData)) {
        return;
    }

    HttpTransaction tx;
    tx.id = nextTransactionId();
    tx.request = request;
    tx.request.id = tx.id;

    if (!responseData.empty()) {
        HttpResponse response;
        response.requestId = tx.id;
        if (HttpParser::parseResponse(responseData, response)) {
            tx.response = response;
            tx.response.id = tx.id;
            GetSystemTime(&tx.response.endTime);
            tx.hasResponse = true;
        }
    }

    addTransaction(tx);
}

bool ProxyServer::receiveData(SOCKET socket, std::string& data, int timeoutMs) {
    data.clear();
    char buffer[8192];
    fd_set readSet;
    int totalTimeout = 0;

    while (m_running) {
        FD_ZERO(&readSet);
        FD_SET(socket, &readSet);

        timeval timeout = {0, 100000};
        int result = select(0, &readSet, NULL, NULL, &timeout);

        if (result > 0) {
            int received = recv(socket, buffer, sizeof(buffer) - 1, 0);
            if (received <= 0) {
                break;
            }
            data.append(buffer, received);
            totalTimeout = 0;

            if (HttpParser::findHeaderEnd(data) != std::string::npos) {
                break;
            }
        } else if (result == 0) {
            totalTimeout += 100;
            if (totalTimeout >= timeoutMs) {
                break;
            }
        } else {
            return false;
        }
    }

    return !data.empty();
}

bool ProxyServer::sendData(SOCKET socket, const std::string& data) {
    int totalSent = 0;
    int remaining = (int)data.size();

    while (remaining > 0) {
        fd_set writeSet;
        FD_ZERO(&writeSet);
        FD_SET(socket, &writeSet);

        timeval timeout = {5, 0};
        int result = select(0, NULL, &writeSet, NULL, &timeout);
        if (result <= 0) return false;

        int sent = send(socket, data.c_str() + totalSent, remaining, 0);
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

void ProxyServer::addTransaction(const HttpTransaction& tx) {
    std::lock_guard<std::mutex> lock(m_transactionsMutex);
    m_transactions.push_back(tx);

    if (m_callback) {
        m_callback(tx);
    }
}

void ProxyServer::clearTransactions() {
    std::lock_guard<std::mutex> lock(m_transactionsMutex);
    m_transactions.clear();
}

const HttpTransaction* ProxyServer::getTransaction(size_t index) const {
    std::lock_guard<std::mutex> lock(m_transactionsMutex);
    if (index >= m_transactions.size()) return nullptr;
    return &m_transactions[index];
}

bool ProxyServer::replayTransaction(size_t index) {
    const HttpTransaction* tx = getTransaction(index);
    if (!tx) return false;

    HttpClient client;
    if (!client.connect(tx->request.host, tx->request.port)) {
        return false;
    }

    std::string requestStr = HttpParser::buildRequest(tx->request);
    if (!client.send(requestStr)) {
        client.disconnect();
        return false;
    }

    std::string responseData = client.receiveAll();
    client.disconnect();

    if (!responseData.empty()) {
        HttpTransaction newTx = *tx;
        newTx.id = nextTransactionId();
        newTx.request.id = newTx.id;
        GetSystemTime(&newTx.request.startTime);

        HttpResponse response;
        response.requestId = newTx.id;
        if (HttpParser::parseResponse(responseData, response)) {
            newTx.response = response;
            newTx.response.id = newTx.id;
            GetSystemTime(&newTx.response.endTime);
            newTx.hasResponse = true;
        }

        addTransaction(newTx);
    }

    return true;
}
