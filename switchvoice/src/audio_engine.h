#pragma once

#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functional>
#include <vector>
#include <atomic>
#include <thread>
#include <mutex>

#include "effects.h"

class AudioEngine {
public:
    using AudioCallback = std::function<void(float* buffer, int frameCount)>;

    AudioEngine();
    ~AudioEngine();

    bool initialize(int sampleRate = 44100, int channels = 1, int bufferSizeMs = 10);
    void shutdown();

    void start();
    void stop();

    bool isRunning() const { return running_; }

    EffectsProcessor& getEffects() { return effects_; }

    void setCaptureDevice(IMMDevice* device);
    void setRenderDevice(IMMDevice* device);

    std::vector<std::pair<std::wstring, std::wstring>> enumerateCaptureDevices();
    std::vector<std::pair<std::wstring, std::wstring>> enumerateRenderDevices();

    int getLatency() const { return latencyMs_; }

private:
    HRESULT initCapture(IMMDevice* device);
    HRESULT initRender(IMMDevice* device);
    void audioThread();

    IMMDevice* captureDevice_;
    IMMDevice* renderDevice_;
    IAudioClient* captureClient_;
    IAudioClient* renderClient_;
    IAudioCaptureClient* captureCaptureClient_;
    IAudioRenderClient* renderRenderClient_;

    WAVEFORMATEX* captureFormat_;
    WAVEFORMATEX* renderFormat_;
    UINT32 bufferSize_;

    std::atomic<bool> running_;
    std::atomic<bool> initialized_;
    std::thread audioThread_;

    int sampleRate_;
    int channels_;
    int latencyMs_;

    EffectsProcessor effects_;

    std::vector<float> processBuffer_;
    std::vector<float> captureBuffer_;
    std::mutex bufferMutex_;

    HANDLE captureEvent_;
    HANDLE renderEvent_;
    HANDLE stopEvent_;
};
