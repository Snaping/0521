#include <windows.h>
#include "FloatingWindow.h"
#include "PerformanceMonitor.h"
#include "GPUMonitor.h"

#define ID_TIMER_UPDATE 1001

PerformanceMonitor g_perfMonitor;
GPUMonitor g_gpuMonitor;
FloatingWindow g_window;

VOID CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) {
    if (idEvent == ID_TIMER_UPDATE) {
        g_perfMonitor.Update();
        g_gpuMonitor.Update();

        SystemMetrics metrics = g_perfMonitor.GetMetrics();
        metrics.gpuUsage = g_gpuMonitor.GetTotalUsage();

        g_window.Update(metrics);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);
    UNREFERENCED_PARAMETER(nCmdShow);

    if (!g_perfMonitor.Initialize()) {
        MessageBox(nullptr, L"初始化性能监视器失败", L"错误", MB_ICONERROR);
        return 1;
    }

    g_gpuMonitor.Initialize();

    if (!g_window.Create(hInstance)) {
        MessageBox(nullptr, L"创建窗口失败", L"错误", MB_ICONERROR);
        return 1;
    }

    g_window.Show();

    SetTimer(g_window.GetHwnd(), ID_TIMER_UPDATE, 1000, TimerProc);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    KillTimer(g_window.GetHwnd(), ID_TIMER_UPDATE);

    return (int)msg.wParam;
}
