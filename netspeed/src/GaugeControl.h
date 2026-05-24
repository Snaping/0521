#pragma once
#include "Common.h"

class GaugeControl {
public:
    GaugeControl();
    ~GaugeControl();

    void SetHWND(HWND hWnd) { this->hWnd = hWnd; }
    void SetValue(double value);
    void SetMaxValue(double max) { maxValue = max; }
    void SetUnit(const std::wstring& u) { unit = u; }
    void SetTitle(const std::wstring& t) { title = t; }
    
    void Paint(HDC hdc);

private:
    HWND hWnd;
    double currentValue;
    double targetValue;
    double maxValue;
    std::wstring unit;
    std::wstring title;

    void DrawArc(HDC hdc, int centerX, int centerY, int radius,
        double startAngle, double endAngle, COLORREF color, int width);
    void DrawNeedle(HDC hdc, int centerX, int centerY, int radius, double angle);
};
