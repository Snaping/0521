#include "FloatingWindow.h"
#include <commctrl.h>
#include <sstream>

#pragma comment(lib, "comctl32.lib")

#define ID_TOGGLE_MODE 1001
#define ID_EXIT 1002

FloatingWindow::FloatingWindow()
    : hwnd_(nullptr)
    , titleFont_(nullptr)
    , textFont_(nullptr)
    , smallFont_(nullptr)
    , mode_(DisplayMode::Compact)
    , isDragging_(false) {
    ZeroMemory(&dragOffset_, sizeof(POINT));
    ZeroMemory(&metrics_, sizeof(SystemMetrics));
}

FloatingWindow::~FloatingWindow() {
    if (titleFont_) DeleteObject(titleFont_);
    if (textFont_) DeleteObject(textFont_);
    if (smallFont_) DeleteObject(smallFont_);
    if (hwnd_) DestroyWindow(hwnd_);
}

bool FloatingWindow::Create(HINSTANCE hInstance) {
    const wchar_t CLASS_NAME[] = L"SystemMonitorWindow";

    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassEx(&wc);

    hwnd_ = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        CLASS_NAME,
        L"System Monitor",
        WS_POPUP,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH_COMPACT, WINDOW_HEIGHT_COMPACT,
        nullptr, nullptr, hInstance, this
    );

    if (!hwnd_) {
        return false;
    }

    SetLayeredWindowAttributes(hwnd_, RGB(0, 0, 0), ALPHA, LWA_ALPHA | LWA_COLORKEY);

    titleFont_ = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    textFont_ = CreateFont(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    smallFont_ = CreateFont(10, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    return true;
}

void FloatingWindow::Show() {
    SetWindowPos(hwnd_, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    ShowWindow(hwnd_, SW_SHOW);
}

void FloatingWindow::Update(const SystemMetrics& metrics) {
    metrics_ = metrics;
    InvalidateRect(hwnd_, nullptr, TRUE);
}

void FloatingWindow::ToggleMode() {
    if (mode_ == DisplayMode::Compact) {
        mode_ = DisplayMode::Detailed;
        SetWindowPos(hwnd_, nullptr, 0, 0, WINDOW_WIDTH_DETAILED, WINDOW_HEIGHT_DETAILED,
            SWP_NOMOVE | SWP_NOZORDER);
    }
    else {
        mode_ = DisplayMode::Compact;
        SetWindowPos(hwnd_, nullptr, 0, 0, WINDOW_WIDTH_COMPACT, WINDOW_HEIGHT_COMPACT,
            SWP_NOMOVE | SWP_NOZORDER);
    }
    InvalidateRect(hwnd_, nullptr, TRUE);
}

LRESULT CALLBACK FloatingWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    FloatingWindow* pThis = nullptr;

    if (msg == WM_CREATE) {
        CREATESTRUCT* pCreate = (CREATESTRUCT*)lParam;
        pThis = (FloatingWindow*)pCreate->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)pThis);
    }
    else {
        pThis = (FloatingWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    if (pThis) {
        return pThis->HandleMessage(msg, wParam, lParam);
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT FloatingWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT:
        OnPaint();
        return 0;

    case WM_LBUTTONDOWN:
        OnLButtonDown(lParam);
        return 0;

    case WM_MOUSEMOVE:
        OnMouseMove(lParam);
        return 0;

    case WM_LBUTTONUP:
        isDragging_ = false;
        return 0;

    case WM_RBUTTONUP:
        OnRButtonUp((HWND)lParam);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wParam) == ID_TOGGLE_MODE) {
            ToggleMode();
        }
        else if (LOWORD(wParam) == ID_EXIT) {
            PostQuitMessage(0);
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProc(hwnd_, msg, wParam, lParam);
    }
}

void FloatingWindow::OnPaint() {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd_, &ps);

    RECT rect;
    GetClientRect(hwnd_, &rect);

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBM = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);
    HBITMAP oldBM = (HBITMAP)SelectObject(memDC, memBM);

    if (mode_ == DisplayMode::Compact) {
        DrawCompactMode(memDC);
    }
    else {
        DrawDetailedMode(memDC);
    }

    BitBlt(hdc, 0, 0, rect.right, rect.bottom, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBM);
    DeleteObject(memBM);
    DeleteDC(memDC);

    EndPaint(hwnd_, &ps);
}

void FloatingWindow::OnLButtonDown(LPARAM lParam) {
    isDragging_ = true;
    dragOffset_.x = LOWORD(lParam);
    dragOffset_.y = HIWORD(lParam);
    SetCapture(hwnd_);
}

void FloatingWindow::OnMouseMove(LPARAM lParam) {
    if (isDragging_) {
        POINT pt;
        GetCursorPos(&pt);
        SetWindowPos(hwnd_, nullptr, pt.x - dragOffset_.x, pt.y - dragOffset_.y,
            0, 0, SWP_NOSIZE | SWP_NOZORDER);
    }
}

void FloatingWindow::OnRButtonUp(HWND hwnd) {
    POINT pt;
    GetCursorPos(&pt);

    HMENU hMenu = CreatePopupMenu();
    AppendMenu(hMenu, MF_STRING, ID_TOGGLE_MODE, L"切换模式");
    AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenu(hMenu, MF_STRING, ID_EXIT, L"退出");

    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd_, nullptr);
    DestroyMenu(hMenu);
}

void FloatingWindow::DrawBackground(HDC hdc) {
    RECT rect;
    GetClientRect(hwnd_, &rect);

    HBRUSH hBrush = CreateSolidBrush(RGB(10, 10, 15));
    FillRect(hdc, &rect, hBrush);
    DeleteObject(hBrush);

    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(100, 100, 150));
    HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
    Rectangle(hdc, 0, 0, rect.right, rect.bottom);
    SelectObject(hdc, oldPen);
    DeleteObject(hPen);
}

void FloatingWindow::DrawText(HDC hdc, int x, int y, const wchar_t* text, COLORREF color, bool bold) {
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, bold ? titleFont_ : textFont_);
    TextOut(hdc, x, y, text, (int)wcslen(text));
}

void FloatingWindow::DrawProgressBar(HDC hdc, int x, int y, int width, int height, double value, COLORREF color) {
    HBRUSH bgBrush = CreateSolidBrush(RGB(30, 30, 45));
    HBRUSH fgBrush = CreateSolidBrush(color);

    RECT bgRect = { x, y, x + width, y + height };
    FillRect(hdc, &bgRect, bgBrush);

    int fillWidth = (int)(width * min(1.0, value / 100.0));
    RECT fgRect = { x, y, x + fillWidth, y + height };
    FillRect(hdc, &fgRect, fgBrush);

    DeleteObject(bgBrush);
    DeleteObject(fgBrush);
}

void FloatingWindow::DrawCompactMode(HDC hdc) {
    DrawBackground(hdc);

    DrawText(hdc, 10, 8, L"系统监控", RGB(255, 255, 255), true);

    wchar_t buffer[128];

    swprintf_s(buffer, L"CPU: %.1f%%", metrics_.cpuTotalUsage);
    DrawText(hdc, 10, 35, buffer, RGB(80, 180, 255));
    DrawProgressBar(hdc, 10, 55, 180, 8, metrics_.cpuTotalUsage, RGB(80, 180, 255));

    swprintf_s(buffer, L"内存: %.1f%%", metrics_.memory.usagePercent);
    DrawText(hdc, 10, 70, buffer, RGB(100, 255, 100));
    DrawProgressBar(hdc, 10, 90, 180, 8, metrics_.memory.usagePercent, RGB(100, 255, 100));

    swprintf_s(buffer, L"GPU: %.1f%%", metrics_.gpuUsage);
    DrawText(hdc, 100, 35, buffer, RGB(255, 200, 80));
}

void FloatingWindow::DrawDetailedMode(HDC hdc) {
    DrawBackground(hdc);

    DrawText(hdc, 10, 8, L"系统性能监控", RGB(255, 255, 255), true);

    int y = 35;
    wchar_t buffer[256];

    DrawText(hdc, 10, y, L"CPU", RGB(80, 180, 255), true);
    y += 20;
    swprintf_s(buffer, L"总使用率: %.1f%%", metrics_.cpuTotalUsage);
    DrawText(hdc, 20, y, buffer, RGB(240, 240, 240));
    DrawProgressBar(hdc, 100, y, 160, 12, metrics_.cpuTotalUsage, RGB(80, 180, 255));
    y += 20;

    int coresToShow = min(4, (int)metrics_.cpuCores.size());
    for (int i = 0; i < coresToShow; ++i) {
        swprintf_s(buffer, L"核心 %d: %.1f%%", i, metrics_.cpuCores[i].usage);
        DrawText(hdc, 30, y, buffer, RGB(220, 220, 220));
        DrawProgressBar(hdc, 110, y, 145, 10, metrics_.cpuCores[i].usage, RGB(60, 140, 200));
        y += 15;
    }

    y += 10;
    DrawText(hdc, 10, y, L"内存", RGB(100, 255, 100), true);
    y += 20;

    double totalGB = metrics_.memory.totalPhysical / (1024.0 * 1024.0 * 1024.0);
    double usedGB = (metrics_.memory.totalPhysical - metrics_.memory.availablePhysical) / (1024.0 * 1024.0 * 1024.0);
    swprintf_s(buffer, L"使用率: %.1f%% (%.1f/%.1f GB)", metrics_.memory.usagePercent, usedGB, totalGB);
    DrawText(hdc, 20, y, buffer, RGB(240, 240, 240));
    DrawProgressBar(hdc, 100, y + 15, 160, 12, metrics_.memory.usagePercent, RGB(100, 255, 100));
    y += 35;

    DrawText(hdc, 10, y, L"GPU", RGB(255, 200, 80), true);
    y += 20;
    swprintf_s(buffer, L"使用率: %.1f%%", metrics_.gpuUsage);
    DrawText(hdc, 20, y, buffer, RGB(240, 240, 240));
    DrawProgressBar(hdc, 100, y, 160, 12, metrics_.gpuUsage, RGB(255, 200, 80));
    y += 25;

    DrawText(hdc, 10, y, L"磁盘", RGB(255, 140, 255), true);
    y += 20;
    swprintf_s(buffer, L"读取: %.2f MB/s", metrics_.disk.readSpeed);
    DrawText(hdc, 20, y, buffer, RGB(240, 240, 240));
    y += 15;
    swprintf_s(buffer, L"写入: %.2f MB/s", metrics_.disk.writeSpeed);
    DrawText(hdc, 20, y, buffer, RGB(240, 240, 240));
    y += 25;

    DrawText(hdc, 10, y, L"网络", RGB(255, 255, 100), true);
    y += 20;
    swprintf_s(buffer, L"上传: %.2f MB/s", metrics_.network.uploadSpeed);
    DrawText(hdc, 20, y, buffer, RGB(240, 240, 240));
    y += 15;
    swprintf_s(buffer, L"下载: %.2f MB/s", metrics_.network.downloadSpeed);
    DrawText(hdc, 20, y, buffer, RGB(240, 240, 240));

    SelectObject(hdc, smallFont_);
    SetTextColor(hdc, RGB(180, 180, 200));
    const wchar_t* tip = L"右键切换模式 / 退出";
    RECT rect;
    GetClientRect(hwnd_, &rect);
    TextOut(hdc, rect.right - 120, rect.bottom - 18, tip, (int)wcslen(tip));
}
