#include "audio_engine.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <functiondiscoverykeys_devpkey.h>
#include <propkey.h>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "mmdevapi.lib")

template <typename T>
void SafeRelease(T** ppT) {
    if (*ppT) {
        (*ppT)->Release();
        *ppT = nullptr;
    }
}

AudioEngine::AudioEngine()
    : captureDevice_(nullptr)
    , renderDevice_(nullptr)
    , captureClient_(nullptr)
    , renderClient_(nullptr)
    , captureCaptureClient_(nullptr)
    , renderRenderClient_(nullptr)
    , captureFormat_(nullptr)
    , renderFormat_(nullptr)
    , bufferSize_(0)
    , running_(false)
    , initialized_(false)
    , sampleRate_(44100)
    , channels_(1)
    , latencyMs_(10)
    , effects_(44100)
    , captureEvent_(nullptr)
    , renderEvent_(nullptr)
    , stopEvent_(nullptr)
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        CoInitialize(nullptr);
    }
}

AudioEngine::~AudioEngine() {
    shutdown();
    CoUninitialize();
}

std::vector<std::pair<std::wstring, std::wstring>> AudioEngine::enumerateCaptureDevices() {
    std::vector<std::pair<std::wstring, std::wstring>> devices;

    IMMDeviceEnumerator* enumerator = nullptr;
    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator), nullptr,
        CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
        reinterpret_cast<void**>(&enumerator));

    if (FAILED(hr)) return devices;

    IMMDeviceCollection* collection = nullptr;
    hr = enumerator->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &collection);
    if (FAILED(hr)) {
        SafeRelease(&enumerator);
        return devices;
    }

    UINT count = 0;
    collection->GetCount(&count);

    for (UINT i = 0; i < count; ++i) {
        IMMDevice* device = nullptr;
        hr = collection->Item(i, &device);
        if (FAILED(hr)) continue;

        LPWSTR id = nullptr;
        device->GetId(&id);

        std::wstring name = L"Unknown";
        IPropertyStore* store = nullptr;
        hr = device->OpenPropertyStore(STGM_READ, &store);
        if (SUCCEEDED(hr)) {
            PROPVARIANT varName;
            PropVariantInit(&varName);
            hr = store->GetValue(PKEY_Device_FriendlyName, &varName);
            if (SUCCEEDED(hr) && varName.vt == VT_LPWSTR) {
                name = varName.pwszVal;
            }
            PropVariantClear(&varName);
            SafeRelease(&store);
        }

        devices.push_back({id ? id : L"", name});
        CoTaskMemFree(id);
        SafeRelease(&device);
    }

    SafeRelease(&collection);
    SafeRelease(&enumerator);
    return devices;
}

std::vector<std::pair<std::wstring, std::wstring>> AudioEngine::enumerateRenderDevices() {
    std::vector<std::pair<std::wstring, std::wstring>> devices;

    IMMDeviceEnumerator* enumerator = nullptr;
    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator), nullptr,
        CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
        reinterpret_cast<void**>(&enumerator));

    if (FAILED(hr)) return devices;

    IMMDeviceCollection* collection = nullptr;
    hr = enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &collection);
    if (FAILED(hr)) {
        SafeRelease(&enumerator);
        return devices;
    }

    UINT count = 0;
    collection->GetCount(&count);

    for (UINT i = 0; i < count; ++i) {
        IMMDevice* device = nullptr;
        hr = collection->Item(i, &device);
        if (FAILED(hr)) continue;

        LPWSTR id = nullptr;
        device->GetId(&id);

        std::wstring name = L"Unknown";
        IPropertyStore* store = nullptr;
        hr = device->OpenPropertyStore(STGM_READ, &store);
        if (SUCCEEDED(hr)) {
            PROPVARIANT varName;
            PropVariantInit(&varName);
            hr = store->GetValue(PKEY_Device_FriendlyName, &varName);
            if (SUCCEEDED(hr) && varName.vt == VT_LPWSTR) {
                name = varName.pwszVal;
            }
            PropVariantClear(&varName);
            SafeRelease(&store);
        }

        devices.push_back({id ? id : L"", name});
        CoTaskMemFree(id);
        SafeRelease(&device);
    }

    SafeRelease(&collection);
    SafeRelease(&enumerator);
    return devices;
}

void AudioEngine::setCaptureDevice(IMMDevice* device) {
    captureDevice_ = device;
    if (captureDevice_) {
        captureDevice_->AddRef();
    }
}

void AudioEngine::setRenderDevice(IMMDevice* device) {
    renderDevice_ = device;
    if (renderDevice_) {
        renderDevice_->AddRef();
    }
}

HRESULT AudioEngine::initCapture(IMMDevice* device) {
    if (!device) return E_POINTER;

    HRESULT hr = device->Activate(
        __uuidof(IAudioClient), CLSCTX_ALL,
        nullptr, reinterpret_cast<void**>(&captureClient_));
    if (FAILED(hr)) return hr;

    hr = captureClient_->GetMixFormat(&captureFormat_);
    if (FAILED(hr)) return hr;

    captureFormat_->nSamplesPerSec = sampleRate_;
    captureFormat_->nChannels = channels_;
    captureFormat_->wBitsPerSample = 32;
    captureFormat_->nBlockAlign = captureFormat_->nChannels * captureFormat_->wBitsPerSample / 8;
    captureFormat_->nAvgBytesPerSec = captureFormat_->nSamplesPerSec * captureFormat_->nBlockAlign;
    captureFormat_->wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    captureFormat_->cbSize = 0;

    REFERENCE_TIME bufferDuration = latencyMs_ * 10000;
    hr = captureClient_->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
        bufferDuration, 0, captureFormat_, nullptr);
    if (FAILED(hr)) {
        CoTaskMemFree(captureFormat_);
        captureFormat_ = nullptr;
        return hr;
    }

    captureEvent_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    hr = captureClient_->SetEventHandle(captureEvent_);
    if (FAILED(hr)) return hr;

    hr = captureClient_->GetService(
        __uuidof(IAudioCaptureClient),
        reinterpret_cast<void**>(&captureCaptureClient_));

    return hr;
}

HRESULT AudioEngine::initRender(IMMDevice* device) {
    if (!device) return E_POINTER;

    HRESULT hr = device->Activate(
        __uuidof(IAudioClient), CLSCTX_ALL,
        nullptr, reinterpret_cast<void**>(&renderClient_));
    if (FAILED(hr)) return hr;

    hr = renderClient_->GetMixFormat(&renderFormat_);
    if (FAILED(hr)) return hr;

    renderFormat_->nSamplesPerSec = sampleRate_;
    renderFormat_->nChannels = channels_;
    renderFormat_->wBitsPerSample = 32;
    renderFormat_->nBlockAlign = renderFormat_->nChannels * renderFormat_->wBitsPerSample / 8;
    renderFormat_->nAvgBytesPerSec = renderFormat_->nSamplesPerSec * renderFormat_->nBlockAlign;
    renderFormat_->wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
    renderFormat_->cbSize = 0;

    REFERENCE_TIME bufferDuration = latencyMs_ * 10000;
    hr = renderClient_->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
        bufferDuration, 0, renderFormat_, nullptr);
    if (FAILED(hr)) {
        CoTaskMemFree(renderFormat_);
        renderFormat_ = nullptr;
        return hr;
    }

    renderEvent_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    hr = renderClient_->SetEventHandle(renderEvent_);
    if (FAILED(hr)) return hr;

    hr = renderClient_->GetService(
        __uuidof(IAudioRenderClient),
        reinterpret_cast<void**>(&renderRenderClient_));

    hr = renderClient_->GetBufferSize(&bufferSize_);

    return hr;
}

bool AudioEngine::initialize(int sampleRate, int channels, int bufferSizeMs) {
    if (initialized_) return true;

    sampleRate_ = sampleRate;
    channels_ = channels;
    latencyMs_ = bufferSizeMs;

    effects_ = EffectsProcessor(sampleRate_);

    IMMDeviceEnumerator* enumerator = nullptr;
    HRESULT hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator), nullptr,
        CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
        reinterpret_cast<void**>(&enumerator));
    if (FAILED(hr)) return false;

    if (!captureDevice_) {
        hr = enumerator->GetDefaultAudioEndpoint(eCapture, eConsole, &captureDevice_);
        if (FAILED(hr)) {
            SafeRelease(&enumerator);
            return false;
        }
    }

    if (!renderDevice_) {
        hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &renderDevice_);
        if (FAILED(hr)) {
            SafeRelease(&enumerator);
            return false;
        }
    }

    SafeRelease(&enumerator);

    hr = initCapture(captureDevice_);
    if (FAILED(hr)) return false;

    hr = initRender(renderDevice_);
    if (FAILED(hr)) return false;

    stopEvent_ = CreateEvent(nullptr, TRUE, FALSE, nullptr);

    processBuffer_.resize(sampleRate_ * latencyMs_ / 1000, 0.0f);
    captureBuffer_.resize(sampleRate_ * latencyMs_ / 1000, 0.0f);

    initialized_ = true;
    return true;
}

void AudioEngine::shutdown() {
    stop();

    if (stopEvent_) {
        CloseHandle(stopEvent_);
        stopEvent_ = nullptr;
    }
    if (captureEvent_) {
        CloseHandle(captureEvent_);
        captureEvent_ = nullptr;
    }
    if (renderEvent_) {
        CloseHandle(renderEvent_);
        renderEvent_ = nullptr;
    }

    SafeRelease(&captureCaptureClient_);
    SafeRelease(&renderRenderClient_);
    SafeRelease(&captureClient_);
    SafeRelease(&renderClient_);

    if (captureFormat_) {
        CoTaskMemFree(captureFormat_);
        captureFormat_ = nullptr;
    }
    if (renderFormat_) {
        CoTaskMemFree(renderFormat_);
        renderFormat_ = nullptr;
    }

    SafeRelease(&captureDevice_);
    SafeRelease(&renderDevice_);

    initialized_ = false;
}

void AudioEngine::start() {
    if (running_ || !initialized_) return;

    ResetEvent(stopEvent_);
    running_ = true;

    captureClient_->Start();
    renderClient_->Start();

    audioThread_ = std::thread(&AudioEngine::audioThread, this);
}

void AudioEngine::stop() {
    if (!running_) return;

    running_ = false;
    SetEvent(stopEvent_);

    if (audioThread_.joinable()) {
        audioThread_.join();
    }

    if (captureClient_) {
        captureClient_->Stop();
    }
    if (renderClient_) {
        renderClient_->Stop();
    }
}

void AudioEngine::audioThread() {
    UINT32 capturePadding = 0;
    int processSize = sampleRate_ * latencyMs_ / 1000;

    while (running_) {
        HANDLE events[3] = { captureEvent_, renderEvent_, stopEvent_ };
        DWORD result = WaitForMultipleObjects(3, events, FALSE, 100);

        if (result == WAIT_OBJECT_0 + 2) break;
        if (result == WAIT_TIMEOUT) continue;

        if (result == WAIT_OBJECT_0) {
            UINT32 packetLength = 0;
            HRESULT hr = captureCaptureClient_->GetNextPacketSize(&packetLength);

            while (packetLength != 0 && running_) {
                BYTE* data = nullptr;
                UINT32 numFrames = 0;
                DWORD flags = 0;

                hr = captureCaptureClient_->GetBuffer(
                    &data, &numFrames, &flags, nullptr, nullptr);

                if (SUCCEEDED(hr) && data) {
                    float* floatData = reinterpret_cast<float*>(data);

                    std::lock_guard<std::mutex> lock(bufferMutex_);
                    for (UINT32 i = 0; i < numFrames && i < static_cast<UINT32>(processSize); ++i) {
                        captureBuffer_[i] = floatData[i * channels_];
                    }

                    effects_.process(captureBuffer_.data(), processBuffer_.data(),
                                    std::min(static_cast<int>(numFrames), processSize));

                    captureCaptureClient_->ReleaseBuffer(numFrames);
                }

                hr = captureCaptureClient_->GetNextPacketSize(&packetLength);
            }
        }

        if (result == WAIT_OBJECT_0 + 1) {
            UINT32 padding = 0;
            renderClient_->GetCurrentPadding(&padding);

            UINT32 available = bufferSize_ - padding;
            if (available > 0) {
                BYTE* data = nullptr;
                HRESULT hr = renderRenderClient_->GetBuffer(available, &data);
                if (SUCCEEDED(hr) && data) {
                    float* floatData = reinterpret_cast<float*>(data);

                    std::lock_guard<std::mutex> lock(bufferMutex_);
                    int frames = std::min(static_cast<UINT32>(processSize), available);
                    for (UINT32 i = 0; i < available; ++i) {
                        if (i < static_cast<UINT32>(frames)) {
                            floatData[i] = processBuffer_[i];
                        } else {
                            floatData[i] = 0.0f;
                        }
                    }

                    renderRenderClient_->ReleaseBuffer(available, 0);
                }
            }
        }
    }
}
