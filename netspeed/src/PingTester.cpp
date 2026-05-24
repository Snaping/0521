#include "PingTester.h"
#include <iostream>

PingTester::PingTester() : hIcmpFile(INVALID_HANDLE_VALUE), initialized(false) {}

PingTester::~PingTester() {
    Cleanup();
}

bool PingTester::Initialize() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return false;
    }

    hIcmpFile = IcmpCreateFile();
    if (hIcmpFile == INVALID_HANDLE_VALUE) {
    }

    initialized = true;
    return true;
}

void PingTester::Cleanup() {
    if (hIcmpFile != INVALID_HANDLE_VALUE) {
        IcmpCloseHandle(hIcmpFile);
        hIcmpFile = INVALID_HANDLE_VALUE;
    }
    if (initialized) {
        WSACleanup();
        initialized = false;
    }
}

double PingTester::TestICMP(const std::wstring& host, int timeoutMs) {
    if (!initialized || hIcmpFile == INVALID_HANDLE_VALUE) {
        return TestTCP(host, 80, timeoutMs);
    }

    char sendData[32] = "NetSpeedTesterPingData";
    constexpr int replySize = sizeof(ICMP_ECHO_REPLY) + 32 + 8;
    std::vector<char> replyBuffer(replySize);

    unsigned long ipAddr;
    std::string hostAnsi;
    std::transform(host.begin(), host.end(), std::back_inserter(hostAnsi),
        [](wchar_t c) { return static_cast<char>(c); });
    
    if (inet_pton(AF_INET, hostAnsi.c_str(), &ipAddr) != 1) {
        addrinfoW hints = {}, *result = nullptr;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        if (GetAddrInfoW(host.c_str(), nullptr, &hints, &result) != 0 || result == nullptr) {
            return TestTCP(host, 80, timeoutMs);
        }

        sockaddr_in* addr = reinterpret_cast<sockaddr_in*>(result->ai_addr);
        ipAddr = addr->sin_addr.S_un.S_addr;
        FreeAddrInfoW(result);
    }

    auto start = std::chrono::high_resolution_clock::now();
    DWORD result = IcmpSendEcho(hIcmpFile, ipAddr, sendData, sizeof(sendData),
        nullptr, replyBuffer.data(), replySize, timeoutMs);

    if (result == 0) {
        return TestTCP(host, 80, timeoutMs);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    ICMP_ECHO_REPLY* reply = reinterpret_cast<ICMP_ECHO_REPLY*>(replyBuffer.data());
    if (reply->Status != 0) {
        return TestTCP(host, 80, timeoutMs);
    }

    return duration.count() / 1000.0;
}

double PingTester::TestTCP(const std::wstring& host, int port, int timeoutMs) {
    if (!initialized) return -1.0;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        return -1.0;
    }

    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    std::string hostAnsi;
    std::transform(host.begin(), host.end(), std::back_inserter(hostAnsi),
        [](wchar_t c) { return static_cast<char>(c); });
    
    if (inet_pton(AF_INET, hostAnsi.c_str(), &serverAddr.sin_addr) != 1) {
        addrinfoW hints = {}, *result = nullptr;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        if (GetAddrInfoW(host.c_str(), std::to_wstring(port).c_str(), &hints, &result) != 0 || result == nullptr) {
            closesocket(sock);
            return -1.0;
        }

        memcpy(&serverAddr, result->ai_addr, sizeof(sockaddr_in));
        FreeAddrInfoW(result);
    }

    auto start = std::chrono::high_resolution_clock::now();
    int connectResult = connect(sock, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr));

    if (connectResult == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK) {
        closesocket(sock);
        return -1.0;
    }

    fd_set writeSet;
    FD_ZERO(&writeSet);
    FD_SET(sock, &writeSet);

    timeval timeout;
    timeout.tv_sec = timeoutMs / 1000;
    timeout.tv_usec = (timeoutMs % 1000) * 1000;

    int selectResult = select(0, nullptr, &writeSet, nullptr, &timeout);
    auto end = std::chrono::high_resolution_clock::now();

    closesocket(sock);

    if (selectResult <= 0) {
        return -1.0;
    }

    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    return duration.count() / 1000.0;
}

std::pair<double, double> PingTester::TestJitterAndLoss(const std::wstring& host, int count, int intervalMs) {
    std::vector<double> latencies;
    int lostPackets = 0;

    for (int i = 0; i < count; i++) {
        double latency = TestICMP(host, 2000);
        if (latency < 0) {
            lostPackets++;
        } else {
            latencies.push_back(latency);
        }

        if (i < count - 1) {
            std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
        }
    }

    double jitter = 0.0;
    double packetLoss = (static_cast<double>(lostPackets) / count) * 100.0;

    if (latencies.size() > 1) {
        double sumDiff = 0.0;
        for (size_t i = 1; i < latencies.size(); i++) {
            sumDiff += std::abs(latencies[i] - latencies[i - 1]);
        }
        jitter = sumDiff / (latencies.size() - 1);
    }

    return { jitter, packetLoss };
}
