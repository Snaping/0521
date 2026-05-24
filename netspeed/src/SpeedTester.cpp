#include "SpeedTester.h"
#include <sstream>
#include <random>

SpeedTester::SpeedTester() : cancelled(false) {}

SpeedTester::~SpeedTester() {
    Cleanup();
}

bool SpeedTester::Initialize() {
    WSADATA wsaData;
    return WSAStartup(MAKEWORD(2, 2), &wsaData) == 0;
}

void SpeedTester::Cleanup() {
    WSACleanup();
}

void SpeedTester::Cancel() {
    cancelled = true;
}

bool SpeedTester::ParseUrl(const std::wstring& url, std::wstring& host, std::wstring& path, int& port) {
    size_t protocolEnd = url.find(L"://");
    std::wstring rest = url;
    
    if (protocolEnd != std::wstring::npos) {
        rest = url.substr(protocolEnd + 3);
    }

    size_t pathStart = rest.find(L'/');
    if (pathStart == std::wstring::npos) {
        host = rest;
        path = L"/";
    } else {
        host = rest.substr(0, pathStart);
        path = rest.substr(pathStart);
    }

    size_t portStart = host.find(L':');
    if (portStart != std::wstring::npos) {
        port = std::stoi(host.substr(portStart + 1));
        host = host.substr(0, portStart);
    } else {
        port = 80;
    }

    return true;
}

static std::string WstringToString(const std::wstring& wstr) {
    std::string result;
    for (wchar_t c : wstr) {
        result += static_cast<char>(c);
    }
    return result;
}

size_t SpeedTester::DownloadChunk(const std::wstring& host, const std::wstring& path, int port,
    long long startPos, long long endPos, std::vector<char>& buffer) {
    
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) return 0;

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    addrinfoW hints = {}, *result = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (GetAddrInfoW(host.c_str(), std::to_wstring(port).c_str(), &hints, &result) != 0 || result == nullptr) {
        closesocket(sock);
        return 0;
    }

    memcpy(&serverAddr, result->ai_addr, sizeof(sockaddr_in));
    FreeAddrInfoW(result);

    if (connect(sock, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(sock);
        return 0;
    }

    std::wstringstream request;
    request << L"GET " << path << L" HTTP/1.1\r\n";
    request << L"Host: " << host << L"\r\n";
    request << L"Range: bytes=" << startPos << L"-" << endPos << L"\r\n";
    request << L"Connection: close\r\n\r\n";

    std::wstring requestStr = request.str();
    std::string requestAnsi = WstringToString(requestStr);

    send(sock, requestAnsi.c_str(), static_cast<int>(requestAnsi.size()), 0);

    size_t totalBytes = 0;
    bool headerEnded = false;
    std::vector<char> recvBuffer(65536);

    while (!cancelled) {
        int bytes = recv(sock, recvBuffer.data(), static_cast<int>(recvBuffer.size()), 0);
        if (bytes <= 0) break;

        if (!headerEnded) {
            std::string data(recvBuffer.data(), bytes);
            size_t headerEnd = data.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                headerEnded = true;
                size_t contentStart = headerEnd + 4;
                if (bytes > static_cast<int>(contentStart)) {
                    size_t contentSize = bytes - contentStart;
                    if (totalBytes + contentSize <= buffer.size()) {
                        memcpy(buffer.data() + totalBytes, recvBuffer.data() + contentStart, contentSize);
                        totalBytes += contentSize;
                    }
                }
            }
        } else {
            if (totalBytes + bytes <= buffer.size()) {
                memcpy(buffer.data() + totalBytes, recvBuffer.data(), bytes);
                totalBytes += bytes;
            } else {
                break;
            }
        }
    }

    closesocket(sock);
    return totalBytes;
}

double SpeedTester::TestDownload(const std::wstring& url, int threadCount,
    std::function<void(double, const std::vector<SpeedPoint>&)> progress) {
    
    cancelled = false;

    std::wstring host, path;
    int port;
    if (!ParseUrl(url, host, path, port)) {
        return 0.0;
    }

    const long long testSize = 10 * 1024 * 1024;
    long long chunkSize = testSize / threadCount;
    
    std::vector<std::vector<char>> buffers(threadCount);
    std::vector<long long> bytesReceived(threadCount, 0);
    for (auto& buf : buffers) {
        buf.resize(static_cast<size_t>(chunkSize + 1024));
    }

    auto startTime = std::chrono::high_resolution_clock::now();
    std::vector<SpeedPoint> waveform;
    std::atomic<long long> totalReceived(0);

    std::vector<std::thread> threads;
    for (int i = 0; i < threadCount; i++) {
        long long start = i * chunkSize;
        long long end = (i == threadCount - 1) ? testSize - 1 : start + chunkSize - 1;
        
        threads.emplace_back([this, &host, &path, port, start, end, &buffers, i, &bytesReceived, &totalReceived]() {
            bytesReceived[i] = DownloadChunk(host, path, port, start, end, buffers[i]);
            totalReceived += bytesReceived[i];
        });
    }

    double lastProgress = 0.0;
    while (!cancelled) {
        bool allDone = true;
        for (auto& t : threads) {
            if (t.joinable()) {
                allDone = false;
                break;
            }
        }
        if (allDone) break;

        auto currentTime = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime).count() / 1000.0;
        
        long long currentTotal = totalReceived.load();
        double currentSpeed = (currentTotal * 8.0) / (elapsed * 1000 * 1000);
        double currentProgress = (static_cast<double>(currentTotal) / testSize) * 100.0;

        if (progress && std::abs(currentProgress - lastProgress) > 1.0) {
            waveform.push_back({ elapsed, currentSpeed });
            progress(currentProgress, waveform);
            lastProgress = currentProgress;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto totalElapsed = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count() / 1000.0;

    long long totalBytes = 0;
    for (auto b : bytesReceived) totalBytes += b;

    double avgSpeed = (totalBytes * 8.0) / (totalElapsed * 1000 * 1000);
    
    if (progress) {
        progress(100.0, waveform);
    }

    return avgSpeed;
}

size_t SpeedTester::UploadChunk(const std::wstring& host, const std::wstring& path, int port,
    const std::vector<char>& data, size_t startPos, size_t endPos) {
    
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) return 0;

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    addrinfoW hints = {}, *result = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (GetAddrInfoW(host.c_str(), std::to_wstring(port).c_str(), &hints, &result) != 0 || result == nullptr) {
        closesocket(sock);
        return 0;
    }

    memcpy(&serverAddr, result->ai_addr, sizeof(sockaddr_in));
    FreeAddrInfoW(result);

    if (connect(sock, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(sock);
        return 0;
    }

    size_t chunkSize = endPos - startPos;
    
    std::wstringstream request;
    request << L"POST " << path << L" HTTP/1.1\r\n";
    request << L"Host: " << host << L"\r\n";
    request << L"Content-Length: " << chunkSize << L"\r\n";
    request << L"Content-Type: application/octet-stream\r\n";
    request << L"Connection: close\r\n\r\n";

    std::wstring requestStr = request.str();
    std::string requestAnsi = WstringToString(requestStr);

    send(sock, requestAnsi.c_str(), static_cast<int>(requestAnsi.size()), 0);

    size_t totalSent = 0;
    size_t pos = startPos;
    const size_t sendBlockSize = 65536;

    while (!cancelled && pos < endPos) {
        size_t toSend = min(sendBlockSize, endPos - pos);
        int sent = send(sock, data.data() + pos, static_cast<int>(toSend), 0);
        if (sent <= 0) break;
        pos += sent;
        totalSent += sent;
    }

    closesocket(sock);
    return totalSent;
}

double SpeedTester::TestUpload(const std::wstring& url, size_t dataSize, int threadCount,
    std::function<void(double, const std::vector<SpeedPoint>&)> progress) {
    
    cancelled = false;

    std::wstring host, path;
    int port;
    if (!ParseUrl(url, host, path, port)) {
        return 0.0;
    }

    std::vector<char> testData(dataSize);
    std::mt19937 gen(42);
    std::uniform_int_distribution<> dis(0, 255);
    for (size_t i = 0; i < dataSize; i++) {
        testData[i] = static_cast<char>(dis(gen));
    }

    size_t chunkSize = dataSize / threadCount;
    std::vector<size_t> bytesSent(threadCount, 0);

    auto startTime = std::chrono::high_resolution_clock::now();
    std::vector<SpeedPoint> waveform;
    std::atomic<size_t> totalSent(0);

    std::vector<std::thread> threads;
    for (int i = 0; i < threadCount; i++) {
        size_t start = i * chunkSize;
        size_t end = (i == threadCount - 1) ? dataSize : start + chunkSize;
        
        threads.emplace_back([this, &host, &path, port, &testData, start, end, &bytesSent, i, &totalSent]() {
            bytesSent[i] = UploadChunk(host, path, port, testData, start, end);
            totalSent += bytesSent[i];
        });
    }

    double lastProgress = 0.0;
    while (!cancelled) {
        bool allDone = true;
        for (auto& t : threads) {
            if (t.joinable()) {
                allDone = false;
                break;
            }
        }
        if (allDone) break;

        auto currentTime = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime).count() / 1000.0;
        
        size_t currentTotal = totalSent.load();
        double currentSpeed = (currentTotal * 8.0) / (elapsed * 1000 * 1000);
        double currentProgress = (static_cast<double>(currentTotal) / dataSize) * 100.0;

        if (progress && std::abs(currentProgress - lastProgress) > 1.0) {
            waveform.push_back({ elapsed, currentSpeed });
            progress(currentProgress, waveform);
            lastProgress = currentProgress;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto totalElapsed = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count() / 1000.0;

    size_t totalBytes = 0;
    for (auto b : bytesSent) totalBytes += b;

    double avgSpeed = (totalBytes * 8.0) / (totalElapsed * 1000 * 1000);
    
    if (progress) {
        progress(100.0, waveform);
    }

    return avgSpeed;
}
