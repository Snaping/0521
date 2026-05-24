#pragma once
#include "Common.h"

class SpeedTester {
public:
    SpeedTester();
    ~SpeedTester();

    bool Initialize();
    void Cleanup();
    void Cancel();

    double TestDownload(const std::wstring& url, int threadCount = 4,
        std::function<void(double, const std::vector<SpeedPoint>&)> progress = nullptr);
    
    double TestUpload(const std::wstring& url, size_t dataSize = 10 * 1024 * 1024, int threadCount = 2,
        std::function<void(double, const std::vector<SpeedPoint>&)> progress = nullptr);

private:
    std::atomic<bool> cancelled;
    std::mutex mtx;

    size_t DownloadChunk(const std::wstring& host, const std::wstring& path, int port,
        long long startPos, long long endPos, std::vector<char>& buffer);
    
    size_t UploadChunk(const std::wstring& host, const std::wstring& path, int port,
        const std::vector<char>& data, size_t startPos, size_t endPos);

    bool ParseUrl(const std::wstring& url, std::wstring& host, std::wstring& path, int& port);
};
