#include "MainWindow.h"
#include <commctrl.h>
#include <windowsx.h>
#include <iomanip>
#include <sstream>

#pragma comment(lib, "comctl32.lib")

#define DOWNLOAD_GAUAGE_ID 2001
#define UPLOAD_GAUAGE_ID 2002
#define PING_GAUAGE_ID 2003
#define WAVEFORM_ID 2004

MainWindow* g_pMainWindow = nullptr;

MainWindow::MainWindow() : hWnd(nullptr) {
    g_pMainWindow = this;
}

MainWindow::~MainWindow() {
    networkTester.Cleanup();
}

bool MainWindow::Create(HINSTANCE hInstance) {
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icex);

    networkTester.Initialize();

    historyManager.LoadHistory();

    WNDCLASSEXW wcex = {};
    wcex.cbSize = sizeof(WNDCLASSEXW);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WindowProc;
    wcex.hInstance = hInstance;
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = L"NetSpeedTesterClass";

    if (!RegisterClassExW(&wcex)) {
        return false;
    }

    hWnd = CreateWindowExW(
        0,
        L"NetSpeedTesterClass",
        L"Net Speed Tester",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1000, 700,
        nullptr,
        nullptr,
        hInstance,
        this
    );

    return hWnd != nullptr;
}

void MainWindow::Show(int nCmdShow) {
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        MainWindow* pThis = reinterpret_cast<MainWindow*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
    }

    MainWindow* pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    if (pThis) {
        return pThis->HandleMessage(uMsg, wParam, lParam);
    }

    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            OnCreate();
            return 0;

        case WM_PAINT:
            OnPaint();
            return 0;

        case WM_SIZE:
            OnSize();
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_START_BUTTON) {
                OnStartTest();
            }
            return 0;

        case WM_TEST_PROGRESS:
            OnTestProgress(wParam, lParam);
            return 0;

        case WM_DRAWITEM: {
            DRAWITEMSTRUCT* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
            if (dis->CtlID == DOWNLOAD_GAUAGE_ID) {
                downloadGauge.Paint(dis->hDC);
            } else if (dis->CtlID == UPLOAD_GAUAGE_ID) {
                uploadGauge.Paint(dis->hDC);
            } else if (dis->CtlID == PING_GAUAGE_ID) {
                pingGauge.Paint(dis->hDC);
            } else if (dis->CtlID == WAVEFORM_ID) {
                waveformControl.Paint(dis->hDC);
            }
            return TRUE;
        }

        case WM_TIMER:
            downloadGauge.SetValue(currentResult.downloadSpeed);
            uploadGauge.SetValue(currentResult.uploadSpeed);
            pingGauge.SetValue(currentResult.latency);
            InvalidateRect(hWaveform, nullptr, TRUE);
            return 0;

        case WM_DESTROY:
            networkTester.Cancel();
            KillTimer(hWnd, 1);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

void MainWindow::OnCreate() {
    hStartButton = CreateWindowW(L"BUTTON", L"Start Test",
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
        10, 10, 120, 35, hWnd, (HMENU)IDC_START_BUTTON,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);

    CreateWindowW(L"STATIC", L"Server:",
        WS_VISIBLE | WS_CHILD,
        150, 15, 80, 25, hWnd, nullptr,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);

    hServerCombo = CreateWindowW(L"COMBOBOX", L"",
        CBS_DROPDOWNLIST | WS_VISIBLE | WS_CHILD,
        230, 12, 200, 200, hWnd, (HMENU)IDC_SERVER_COMBO,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);

    CreateWindowW(L"STATIC", L"History:",
        WS_VISIBLE | WS_CHILD,
        10, 60, 80, 25, hWnd, nullptr,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);

    hHistoryList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_VISIBLE | WS_CHILD | WS_VSCROLL | LBS_NOTIFY,
        10, 85, 300, 200, hWnd, (HMENU)IDC_HISTORY_LIST,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);

    hDownloadGauge = CreateWindowW(L"STATIC", L"",
        WS_VISIBLE | WS_CHILD | SS_OWNERDRAW,
        330, 60, 200, 180, hWnd, (HMENU)DOWNLOAD_GAUAGE_ID,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);
    downloadGauge.SetHWND(hDownloadGauge);
    downloadGauge.SetMaxValue(1000);
    downloadGauge.SetUnit(L"Mbps");
    downloadGauge.SetTitle(L"Download");

    hUploadGauge = CreateWindowW(L"STATIC", L"",
        WS_VISIBLE | WS_CHILD | SS_OWNERDRAW,
        550, 60, 200, 180, hWnd, (HMENU)UPLOAD_GAUAGE_ID,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);
    uploadGauge.SetHWND(hUploadGauge);
    uploadGauge.SetMaxValue(500);
    uploadGauge.SetUnit(L"Mbps");
    uploadGauge.SetTitle(L"Upload");

    hPingGauge = CreateWindowW(L"STATIC", L"",
        WS_VISIBLE | WS_CHILD | SS_OWNERDRAW,
        770, 60, 200, 180, hWnd, (HMENU)PING_GAUAGE_ID,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);
    pingGauge.SetHWND(hPingGauge);
    pingGauge.SetMaxValue(200);
    pingGauge.SetUnit(L"ms");
    pingGauge.SetTitle(L"Latency");

    CreateWindowW(L"STATIC", L"Speed Waveform:",
        WS_VISIBLE | WS_CHILD,
        10, 295, 120, 25, hWnd, nullptr,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);

    hWaveform = CreateWindowW(L"STATIC", L"",
        WS_VISIBLE | WS_CHILD | SS_OWNERDRAW,
        10, 320, 960, 200, hWnd, (HMENU)WAVEFORM_ID,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);
    waveformControl.SetHWND(hWaveform);
    waveformControl.SetMaxSpeed(100);

    CreateWindowW(L"STATIC", L"Details:",
        WS_VISIBLE | WS_CHILD,
        10, 530, 80, 25, hWnd, nullptr,
        (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE), nullptr);

    PopulateServers();
    PopulateHistory();

    SetTimer(hWnd, 1, 50, nullptr);

    HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    
    SendMessage(hStartButton, WM_SETFONT, (WPARAM)hFont, TRUE);
}

void MainWindow::OnPaint() {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    RECT rc;
    GetClientRect(hWnd, &rc);

    HBRUSH hBgBrush = CreateSolidBrush(RGB(25, 30, 40));
    FillRect(hdc, &rc, hBgBrush);
    DeleteObject(hBgBrush);

    std::wostringstream details;
    details << L"Jitter: " << std::fixed << std::setprecision(1) << currentResult.jitter << L" ms  |  ";
    details << L"Packet Loss: " << std::fixed << std::setprecision(1) << currentResult.packetLoss << L" %  |  ";
    details << L"Server: " << currentResult.serverName;

    HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, RGB(200, 210, 230));
    SetBkMode(hdc, TRANSPARENT);

    RECT detailsRect = { 10, 555, rc.right - 10, 585 };
    DrawText(hdc, details.str().c_str(), -1, &detailsRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);

    EndPaint(hWnd, &ps);
}

void MainWindow::OnSize() {
    RECT rc;
    GetClientRect(hWnd, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;

    if (width > 980 && height > 600) {
        SetWindowPos(hWaveform, nullptr, 0, 0, width - 20, 200, SWP_NOMOVE | SWP_NOZORDER);
    }
}

void MainWindow::OnStartTest() {
    if (networkTester.GetState() != TestState::Idle &&
        networkTester.GetState() != TestState::Complete &&
        networkTester.GetState() != TestState::Error) {
        networkTester.Cancel();
        SetWindowTextW(hStartButton, L"Start Test");
        return;
    }

    int sel = ComboBox_GetCurSel(hServerCombo);
    if (sel < 0) {
        sel = 0;
        ComboBox_SetCurSel(hServerCombo, 0);
    }

    const auto& servers = networkTester.GetServers();
    if (sel >= static_cast<int>(servers.size())) return;

    currentResult = {};
    waveformControl.Clear();
    currentWaveform.clear();

    SetWindowTextW(hStartButton, L"Cancel");

    networkTester.StartTest(servers[sel],
        [this](TestState state, double progress, const SpeedTestResult& result) {
            TestProgressData* data = new TestProgressData{ state, progress, result };
            PostMessage(hWnd, WM_TEST_PROGRESS, 0, reinterpret_cast<LPARAM>(data));
        });
}

void MainWindow::OnTestProgress(WPARAM wParam, LPARAM lParam) {
    TestProgressData* data = reinterpret_cast<TestProgressData*>(lParam);
    if (!data) return;

    currentResult = data->result;

    if (data->state == TestState::Download || data->state == TestState::Upload) {
        double currentSpeed = (data->state == TestState::Download) ? 
            currentResult.downloadSpeed : currentResult.uploadSpeed;
        waveformControl.AddPoint(currentSpeed);
    }

    InvalidateRect(hWnd, nullptr, TRUE);

    if (data->state == TestState::Complete) {
        SetWindowTextW(hStartButton, L"Start Test");
        historyManager.AddRecord(currentResult);
        PopulateHistory();
    } else if (data->state == TestState::Error) {
        SetWindowTextW(hStartButton, L"Start Test");
    }

    delete data;
}

void MainWindow::PopulateServers() {
    const auto& servers = networkTester.GetServers();
    for (const auto& server : servers) {
        ComboBox_AddString(hServerCombo, server.name.c_str());
    }
    if (!servers.empty()) {
        ComboBox_SetCurSel(hServerCombo, 0);
    }
}

void MainWindow::PopulateHistory() {
    ListBox_ResetContent(hHistoryList);
    const auto& history = historyManager.GetHistory();
    
    for (const auto& record : history) {
        auto time = std::chrono::system_clock::to_time_t(record.timestamp);
        tm tm_time;
        localtime_s(&tm_time, &time);

        std::wostringstream oss;
        oss << std::put_time(&tm_time, L"%m-%d %H:%M") << L"  ";
        oss << std::fixed << std::setprecision(0) << record.downloadSpeed << L"/";
        oss << std::fixed << std::setprecision(0) << record.uploadSpeed << L" Mbps";

        ListBox_AddString(hHistoryList, oss.str().c_str());
    }
}
