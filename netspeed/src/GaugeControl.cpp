#include "GaugeControl.h"
#include <cmath>

GaugeControl::GaugeControl()
    : hWnd(nullptr), currentValue(0), targetValue(0), maxValue(100), unit(L"Mbps"), title(L"") {}

GaugeControl::~GaugeControl() {}

void GaugeControl::SetValue(double value) {
    targetValue = value;
    currentValue += (targetValue - currentValue) * 0.15;
    
    if (hWnd) {
        InvalidateRect(hWnd, nullptr, TRUE);
    }
}

void GaugeControl::DrawArc(HDC hdc, int centerX, int centerY, int radius,
    double startAngle, double endAngle, COLORREF color, int width) {
    
    HPEN hPen = CreatePen(PS_SOLID, width, color);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    double startRad = (startAngle - 90) * 3.14159 / 180.0;
    double endRad = (endAngle - 90) * 3.14159 / 180.0;

    for (double angle = startRad; angle < endRad; angle += 0.01) {
        int x1 = centerX + (int)((radius - width / 2) * cos(angle));
        int y1 = centerY + (int)((radius - width / 2) * sin(angle));
        int x2 = centerX + (int)((radius + width / 2) * cos(angle));
        int y2 = centerY + (int)((radius + width / 2) * sin(angle));
        MoveToEx(hdc, x1, y1, nullptr);
        LineTo(hdc, x2, y2);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

void GaugeControl::DrawNeedle(HDC hdc, int centerX, int centerY, int radius, double angle) {
    double rad = (angle - 90) * 3.14159 / 180.0;
    
    int needleEndX = centerX + (int)(radius * cos(rad));
    int needleEndY = centerY + (int)(radius * sin(rad));

    double leftRad = rad - 3.14159 / 2;
    double rightRad = rad + 3.14159 / 2;
    
    int baseWidth = 6;
    int leftX = centerX + (int)(baseWidth * cos(leftRad));
    int leftY = centerY + (int)(baseWidth * sin(leftRad));
    int rightX = centerX + (int)(baseWidth * cos(rightRad));
    int rightY = centerY + (int)(baseWidth * sin(rightRad));

    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(200, 50, 50));
    HBRUSH hBrush = CreateSolidBrush(RGB(220, 60, 60));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);

    POINT points[3] = {
        { leftX, leftY },
        { needleEndX, needleEndY },
        { rightX, rightY }
    };
    Polygon(hdc, points, 3);

    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hPen);
    DeleteObject(hBrush);
}

void GaugeControl::Paint(HDC hdc) {
    RECT rc;
    GetClientRect(hWnd, &rc);

    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    int centerX = width / 2;
    int centerY = height / 2 + 20;
    int radius = min(width, height) / 2 - 30;

    HBRUSH hBgBrush = CreateSolidBrush(RGB(30, 35, 45));
    FillRect(hdc, &rc, hBgBrush);
    DeleteObject(hBgBrush);

    DrawArc(hdc, centerX, centerY, radius, -135, 135, RGB(60, 70, 85), 12);

    double valueRatio = min(currentValue / maxValue, 1.0);
    double endAngle = -135 + valueRatio * 270;
    
    COLORREF arcColor;
    if (valueRatio < 0.5) {
        arcColor = RGB(80, 200, 120);
    } else if (valueRatio < 0.8) {
        arcColor = RGB(255, 200, 80);
    } else {
        arcColor = RGB(255, 100, 100);
    }
    
    DrawArc(hdc, centerX, centerY, radius, -135, endAngle, arcColor, 12);

    DrawNeedle(hdc, centerX, centerY, radius - 20, endAngle);

    HBRUSH hCenterBrush = CreateSolidBrush(RGB(45, 50, 60));
    HPEN hCenterPen = CreatePen(PS_SOLID, 2, RGB(80, 90, 110));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hCenterPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hCenterBrush);
    Ellipse(hdc, centerX - 15, centerY - 15, centerX + 15, centerY + 15);
    SelectObject(hdc, hOldPen);
    SelectObject(hdc, hOldBrush);
    DeleteObject(hCenterBrush);
    DeleteObject(hCenterPen);

    HFONT hTitleFont = CreateFont(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hTitleFont);
    SetTextColor(hdc, RGB(180, 190, 210));
    SetBkMode(hdc, TRANSPARENT);

    RECT titleRect = { 0, 10, width, 40 };
    DrawText(hdc, title.c_str(), -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    HFONT hValueFont = CreateFont(36, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    SelectObject(hdc, hValueFont);
    SetTextColor(hdc, RGB(240, 245, 255));

    std::wstring valueStr = std::to_wstring(static_cast<int>(currentValue));
    RECT valueRect = { 0, centerY - radius + 30, width, centerY + radius - 30 };
    DrawText(hdc, valueStr.c_str(), -1, &valueRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    HFONT hUnitFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    SelectObject(hdc, hUnitFont);
    SetTextColor(hdc, RGB(140, 150, 170));

    RECT unitRect = { 0, centerY + 30, width, centerY + 60 };
    DrawText(hdc, unit.c_str(), -1, &unitRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
    DeleteObject(hTitleFont);
    DeleteObject(hValueFont);
    DeleteObject(hUnitFont);
}
