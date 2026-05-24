#pragma once

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <thread>
#include <memory>
#include <functional>
#include <chrono>
#include <deque>
#include <fstream>
#include <algorithm>

#ifndef RGBA
#define RGBA(r,g,b,a) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)|(((DWORD)(BYTE)(a))<<24)))
#endif

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")

struct SpeedTestResult {
    double downloadSpeed;
    double uploadSpeed;
    double latency;
    double jitter;
    double packetLoss;
    std::wstring serverName;
    std::chrono::system_clock::time_point timestamp;
};

struct SpeedPoint {
    double time;
    double speed;
};

enum class TestState {
    Idle,
    Ping,
    Download,
    Upload,
    Complete,
    Error
};
