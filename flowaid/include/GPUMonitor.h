#pragma once

#include <windows.h>
#include <vector>
#include <string>

struct GPUInfo {
    std::wstring name;
    double usage;
    UINT dedicatedMemory;
    UINT sharedMemory;
};

class GPUMonitor {
public:
    GPUMonitor();
    ~GPUMonitor();

    bool Initialize();
    void Update();
    double GetTotalUsage() const;
    const std::vector<GPUInfo>& GetGPUs() const;

private:
    bool InitializeDXGI();
    bool QueryGPUUsage();

    struct Impl;
    Impl* impl_;

    std::vector<GPUInfo> gpus_;
    double totalUsage_;
};
