#pragma once

#include <windows.h>
#include "PerformanceMonitor.h"
#include "GPUMonitor.h"

enum class DisplayMode {
    Compact,
    Detailed
};

class FloatingWindow {
public:
    FloatingWindow();
    ~FloatingWindow();

    bool Create(HINSTANCE hInstance);
    void Show();
    void Update(const SystemMetrics& metrics);
    void ToggleMode();

    HWND GetHwnd() const { return hwnd_; }

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void OnPaint();
    void OnLButtonDown(LPARAM lParam);
    void OnMouseMove(LPARAM lParam);
    void OnRButtonUp(HWND hwnd);
    void DrawCompactMode(HDC hdc);
    void DrawDetailedMode(HDC hdc);

    void DrawBackground(HDC hdc);
    void DrawText(HDC hdc, int x, int y, const wchar_t* text, COLORREF color, bool bold = false);
    void DrawProgressBar(HDC hdc, int x, int y, int width, int height, double value, COLORREF color);

    HWND hwnd_;
    HFONT titleFont_;
    HFONT textFont_;
    HFONT smallFont_;

    DisplayMode mode_;
    bool isDragging_;
    POINT dragOffset_;

    SystemMetrics metrics_;

    static const int WINDOW_WIDTH_COMPACT = 200;
    static const int WINDOW_HEIGHT_COMPACT = 120;
    static const int WINDOW_WIDTH_DETAILED = 280;
    static const int WINDOW_HEIGHT_DETAILED = 380;
    static const int ALPHA = 200;
};
