#include "GPUMonitor.h"
#include <dxgi1_4.h>
#include <d3d11.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <vector>
#include <algorithm>

#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "pdh.lib")

#ifndef PDH_MORE_DATA
#define PDH_MORE_DATA 0x800007D2L
#endif

struct GPUMonitor::Impl {
    HQUERY hQuery;
    std::vector<HCOUNTER> usageCounters;
    bool usePDH;

    Impl() : hQuery(nullptr), usePDH(false) {}
};

GPUMonitor::GPUMonitor()
    : impl_(new Impl())
    , totalUsage_(0.0) {
}

GPUMonitor::~GPUMonitor() {
    if (impl_->hQuery) {
        PdhCloseQuery(impl_->hQuery);
    }
    delete impl_;
}

bool GPUMonitor::Initialize() {
    InitializeDXGI();

    if (PdhOpenQuery(nullptr, 0, &impl_->hQuery) != ERROR_SUCCESS) {
        return true;
    }

    impl_->usePDH = true;

    std::vector<wchar_t> instances(16384);
    DWORD instancesSize = 16384;
    DWORD counterSize = 0;

    PDH_STATUS status = PdhEnumObjectItems(nullptr, nullptr, L"GPU Engine",
        nullptr, &counterSize,
        instances.data(), &instancesSize,
        PERF_DETAIL_WIZARD, 0);

    if (status == PDH_MORE_DATA) {
        instances.resize(instancesSize);
        status = PdhEnumObjectItems(nullptr, nullptr, L"GPU Engine",
            nullptr, &counterSize,
            instances.data(), &instancesSize,
            PERF_DETAIL_WIZARD, 0);
    }

    if (status == ERROR_SUCCESS) {
        wchar_t* ptr = instances.data();
        while (*ptr) {
            std::wstring instanceName = ptr;
            if (instanceName.find(L"3D") != std::wstring::npos) {
                wchar_t engPath[512];
                swprintf_s(engPath, L"\\GPU Engine(%s)\\Utilization Percentage", ptr);
                HCOUNTER hCounter;
                if (PdhAddCounter(impl_->hQuery, engPath, 0, &hCounter) == ERROR_SUCCESS) {
                    impl_->usageCounters.push_back(hCounter);
                }
            }
            ptr += wcslen(ptr) + 1;
        }
    }



    if (impl_->hQuery) {
        PdhCollectQueryData(impl_->hQuery);
    }

    return true;
}

bool GPUMonitor::InitializeDXGI() {
    IDXGIFactory4* pFactory = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory4), (void**)&pFactory))) {
        GPUInfo dummy;
        dummy.name = L"Default GPU";
        dummy.usage = 0.0;
        dummy.dedicatedMemory = 0;
        dummy.sharedMemory = 0;
        gpus_.push_back(dummy);
        return false;
    }

    for (UINT i = 0; ; ++i) {
        IDXGIAdapter1* pAdapter = nullptr;
        HRESULT hr = pFactory->EnumAdapters1(i, &pAdapter);
        if (hr == DXGI_ERROR_NOT_FOUND) {
            break;
        }
        if (FAILED(hr)) {
            break;
        }

        DXGI_ADAPTER_DESC1 desc;
        pAdapter->GetDesc1(&desc);

        GPUInfo gpu;
        gpu.name = desc.Description;
        gpu.usage = 0.0;
        gpu.dedicatedMemory = (UINT)(desc.DedicatedVideoMemory / 1024 / 1024);
        gpu.sharedMemory = (UINT)(desc.SharedSystemMemory / 1024 / 1024);
        gpus_.push_back(gpu);

        pAdapter->Release();
    }

    pFactory->Release();

    if (gpus_.empty()) {
        GPUInfo dummy;
        dummy.name = L"Default GPU";
        dummy.usage = 0.0;
        dummy.dedicatedMemory = 0;
        dummy.sharedMemory = 0;
        gpus_.push_back(dummy);
    }

    return true;
}

bool GPUMonitor::QueryGPUUsage() {
    if (!impl_->usePDH || !impl_->hQuery || impl_->usageCounters.empty()) {
        return false;
    }

    PdhCollectQueryData(impl_->hQuery);

    double maxUsage = 0.0;
    for (auto counter : impl_->usageCounters) {
        PDH_FMT_COUNTERVALUE counterVal;
        if (PdhGetFormattedCounterValue(counter, PDH_FMT_DOUBLE, nullptr, &counterVal) == ERROR_SUCCESS) {
            if (counterVal.doubleValue > maxUsage) {
                maxUsage = counterVal.doubleValue;
            }
        }
    }

    totalUsage_ = min(maxUsage, 100.0);
    for (auto& gpu : gpus_) {
        gpu.usage = totalUsage_;
    }

    return true;
}

void GPUMonitor::Update() {
    if (!QueryGPUUsage()) {
        for (auto& gpu : gpus_) {
            gpu.usage = 0.0;
        }
        totalUsage_ = 0.0;
    }
}

double GPUMonitor::GetTotalUsage() const {
    return totalUsage_;
}

const std::vector<GPUInfo>& GPUMonitor::GetGPUs() const {
    return gpus_;
}
