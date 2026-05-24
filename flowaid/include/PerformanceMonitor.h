#pragma once

#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <vector>
#include <string>
#include <map>

#pragma comment(lib, "pdh.lib")

struct SystemMetrics {
    struct CPUCore {
        int coreId;
        double usage;
    };

    struct MemoryInfo {
        DWORDLONG totalPhysical;
        DWORDLONG availablePhysical;
        double usagePercent;
    };

    struct DiskInfo {
        double readSpeed;
        double writeSpeed;
    };

    struct NetworkInfo {
        double uploadSpeed;
        double downloadSpeed;
    };

    std::vector<CPUCore> cpuCores;
    double cpuTotalUsage;
    MemoryInfo memory;
    DiskInfo disk;
    NetworkInfo network;
    double gpuUsage;
};

class PerformanceMonitor {
public:
    PerformanceMonitor();
    ~PerformanceMonitor();

    bool Initialize();
    void Update();
    const SystemMetrics& GetMetrics() const;

private:
    bool InitializeCounters();
    void EnumerateCores();
    void EnumerateDisks();
    void EnumerateNetworkInterfaces();

    HQUERY hQuery_;
    SystemMetrics metrics_;

    std::vector<HCOUNTER> cpuCoreCounters_;
    HCOUNTER cpuTotalCounter_;

    HCOUNTER diskReadCounter_;
    HCOUNTER diskWriteCounter_;

    std::vector<HCOUNTER> netRecvCounters_;
    std::vector<HCOUNTER> netSendCounters_;

    ULONGLONG lastUpdateTime_;
    DWORDLONG lastDiskRead_;
    DWORDLONG lastDiskWrite_;
    std::vector<DWORDLONG> lastNetRecv_;
    std::vector<DWORDLONG> lastNetSend_;

    std::wstring diskInstance_;
    std::vector<std::wstring> netInstances_;
};
