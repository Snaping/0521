#pragma once
#include "Common.h"
#include "NetworkTester.h"
#include "GaugeControl.h"
#include "WaveformControl.h"
#include "HistoryManager.h"

#define WM_TEST_PROGRESS (WM_USER + 100)
#define IDC_START_BUTTON 1001
#define IDC_SERVER_COMBO 1002
#define IDC_HISTORY_LIST 1003

struct TestProgressData {
    TestState state;
    double progress;
    SpeedTestResult result;
};

class MainWindow {
public:
    MainWindow();
    ~MainWindow();

    bool Create(HINSTANCE hInstance);
    void Show(int nCmdShow);
    HWND GetHWND() const { return hWnd; }

private:
    HWND hWnd;
    HWND hStartButton;
    HWND hServerCombo;
    HWND hHistoryList;
    HWND hDownloadGauge;
    HWND hUploadGauge;
    HWND hPingGauge;
    HWND hWaveform;

    NetworkTester networkTester;
    HistoryManager historyManager;
    
    GaugeControl downloadGauge;
    GaugeControl uploadGauge;
    GaugeControl pingGauge;
    WaveformControl waveformControl;

    SpeedTestResult currentResult;
    std::vector<SpeedPoint> currentWaveform;

    static LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);

    void OnCreate();
    void OnPaint();
    void OnSize();
    void OnStartTest();
    void OnTestProgress(WPARAM wParam, LPARAM lParam);
    void UpdateUI();
    void PopulateServers();
    void PopulateHistory();
    static DWORD WINAPI TestThreadProc(LPVOID lpParam);
};
