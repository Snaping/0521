#pragma once
#include "Common.h"

class PingTester {
public:
    PingTester();
    ~PingTester();

    bool Initialize();
    void Cleanup();

    double TestICMP(const std::wstring& host, int timeoutMs = 3000);
    double TestTCP(const std::wstring& host, int port, int timeoutMs = 3000);
    
    std::pair<double, double> TestJitterAndLoss(const std::wstring& host, int count = 10, int intervalMs = 100);

private:
    HANDLE hIcmpFile;
    bool initialized;
};
