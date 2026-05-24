#include "PerformanceMonitor.h"
#include <pdh.h>
#include <pdhmsg.h>
#include <sstream>
#include <algorithm>

#pragma comment(lib, "pdh.lib")

#ifndef PDH_MORE_DATA
#define PDH_MORE_DATA 0x800007D2L
#endif

PerformanceMonitor::PerformanceMonitor()
    : hQuery_(nullptr)
    , cpuTotalCounter_(nullptr)
    , diskReadCounter_(nullptr)
    , diskWriteCounter_(nullptr)
    , lastUpdateTime_(0)
    , lastDiskRead_(0)
    , lastDiskWrite_(0) {
    metrics_.cpuTotalUsage = 0.0;
    metrics_.gpuUsage = 0.0;
    metrics_.disk.readSpeed = 0.0;
    metrics_.disk.writeSpeed = 0.0;
    metrics_.network.uploadSpeed = 0.0;
    metrics_.network.downloadSpeed = 0.0;
}

PerformanceMonitor::~PerformanceMonitor() {
    if (hQuery_) {
        PdhCloseQuery(hQuery_);
    }
}

bool PerformanceMonitor::Initialize() {
    PDH_STATUS status = PdhOpenQuery(nullptr, 0, &hQuery_);
    if (status != ERROR_SUCCESS) {
        return false;
    }

    EnumerateCores();
    EnumerateDisks();
    EnumerateNetworkInterfaces();

    return InitializeCounters();
}

void PerformanceMonitor::EnumerateCores() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    for (DWORD i = 0; i < sysInfo.dwNumberOfProcessors; ++i) {
        metrics_.cpuCores.push_back({ (int)i, 0.0 });
    }
}

void PerformanceMonitor::EnumerateDisks() {
    diskInstance_ = L"_Total";
}

void PerformanceMonitor::EnumerateNetworkInterfaces() {
    std::vector<wchar_t> instances(16384);
    DWORD instancesSize = 16384;
    DWORD counterSize = 0;

    PDH_STATUS status = PdhEnumObjectItems(nullptr, nullptr, L"Network Interface",
        nullptr, &counterSize,
        instances.data(), &instancesSize,
        PERF_DETAIL_WIZARD, 0);

    if (status == PDH_MORE_DATA) {
        instances.resize(instancesSize);
        status = PdhEnumObjectItems(nullptr, nullptr, L"Network Interface",
            nullptr, &counterSize,
            instances.data(), &instancesSize,
            PERF_DETAIL_WIZARD, 0);
    }

    if (status == ERROR_SUCCESS) {
        wchar_t* ptr = instances.data();
        while (*ptr) {
            netInstances_.push_back(ptr);
            ptr += wcslen(ptr) + 1;
        }
    }
}

bool PerformanceMonitor::InitializeCounters() {
    PDH_STATUS status;

    std::wstring cpuTotalPath = L"\\Processor(_Total)\\% Processor Time";
    status = PdhAddCounter(hQuery_, cpuTotalPath.c_str(), 0, &cpuTotalCounter_);

    for (size_t i = 0; i < metrics_.cpuCores.size(); ++i) {
        std::wstringstream ss;
        ss << L"\\Processor(" << metrics_.cpuCores[i].coreId << L")\\% Processor Time";
        HCOUNTER hCounter;
        status = PdhAddCounter(hQuery_, ss.str().c_str(), 0, &hCounter);
        if (status == ERROR_SUCCESS) {
            cpuCoreCounters_.push_back(hCounter);
        }
    }

    std::wstring diskReadPath = L"\\PhysicalDisk(_Total)\\Disk Read Bytes/sec";
    std::wstring diskWritePath = L"\\PhysicalDisk(_Total)\\Disk Write Bytes/sec";
    PdhAddCounter(hQuery_, diskReadPath.c_str(), 0, &diskReadCounter_);
    PdhAddCounter(hQuery_, diskWritePath.c_str(), 0, &diskWriteCounter_);

    for (const auto& instance : netInstances_) {
        std::wstring recvPath = L"\\Network Interface(" + instance + L")\\Bytes Received/sec";
        std::wstring sendPath = L"\\Network Interface(" + instance + L")\\Bytes Sent/sec";

        HCOUNTER recvCounter, sendCounter;
        if (PdhAddCounter(hQuery_, recvPath.c_str(), 0, &recvCounter) == ERROR_SUCCESS) {
            netRecvCounters_.push_back(recvCounter);
            lastNetRecv_.push_back(0);
        }
        if (PdhAddCounter(hQuery_, sendPath.c_str(), 0, &sendCounter) == ERROR_SUCCESS) {
            netSendCounters_.push_back(sendCounter);
            lastNetSend_.push_back(0);
        }
    }

    PdhCollectQueryData(hQuery_);
    Sleep(100);
    PdhCollectQueryData(hQuery_);

    return true;
}

void PerformanceMonitor::Update() {
    PdhCollectQueryData(hQuery_);

    PDH_FMT_COUNTERVALUE counterVal;
    if (cpuTotalCounter_) {
        PdhGetFormattedCounterValue(cpuTotalCounter_, PDH_FMT_DOUBLE, nullptr, &counterVal);
        metrics_.cpuTotalUsage = counterVal.doubleValue;
        if (metrics_.cpuTotalUsage > 100.0) metrics_.cpuTotalUsage = 100.0;
        if (metrics_.cpuTotalUsage < 0) metrics_.cpuTotalUsage = 0;
    }

    for (size_t i = 0; i < cpuCoreCounters_.size() && i < metrics_.cpuCores.size(); ++i) {
        PdhGetFormattedCounterValue(cpuCoreCounters_[i], PDH_FMT_DOUBLE, nullptr, &counterVal);
        metrics_.cpuCores[i].usage = counterVal.doubleValue;
        if (metrics_.cpuCores[i].usage > 100.0) metrics_.cpuCores[i].usage = 100.0;
        if (metrics_.cpuCores[i].usage < 0) metrics_.cpuCores[i].usage = 0;
    }

    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memStatus);
    metrics_.memory.totalPhysical = memStatus.ullTotalPhys;
    metrics_.memory.availablePhysical = memStatus.ullAvailPhys;
    metrics_.memory.usagePercent = 100.0 - (double)memStatus.ullAvailPhys / memStatus.ullTotalPhys * 100.0;

    if (diskReadCounter_) {
        PdhGetFormattedCounterValue(diskReadCounter_, PDH_FMT_DOUBLE, nullptr, &counterVal);
        metrics_.disk.readSpeed = counterVal.doubleValue / 1024.0 / 1024.0;
    }
    if (diskWriteCounter_) {
        PdhGetFormattedCounterValue(diskWriteCounter_, PDH_FMT_DOUBLE, nullptr, &counterVal);
        metrics_.disk.writeSpeed = counterVal.doubleValue / 1024.0 / 1024.0;
    }

    double totalRecv = 0, totalSend = 0;
    for (size_t i = 0; i < netRecvCounters_.size(); ++i) {
        PdhGetFormattedCounterValue(netRecvCounters_[i], PDH_FMT_DOUBLE, nullptr, &counterVal);
        totalRecv += counterVal.doubleValue;
    }
    for (size_t i = 0; i < netSendCounters_.size(); ++i) {
        PdhGetFormattedCounterValue(netSendCounters_[i], PDH_FMT_DOUBLE, nullptr, &counterVal);
        totalSend += counterVal.doubleValue;
    }
    metrics_.network.downloadSpeed = totalRecv / 1024.0 / 1024.0;
    metrics_.network.uploadSpeed = totalSend / 1024.0 / 1024.0;
}

const SystemMetrics& PerformanceMonitor::GetMetrics() const {
    return metrics_;
}
