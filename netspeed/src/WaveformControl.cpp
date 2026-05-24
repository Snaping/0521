#include "WaveformControl.h"
#include <algorithm>

WaveformControl::WaveformControl() : hWnd(nullptr), maxSpeed(100.0) {}

WaveformControl::~WaveformControl() {}

void WaveformControl::AddPoint(double speed) {
    std::lock_guard<std::mutex> lock(mtx);
    speedHistory.push_back(speed);
    while (speedHistory.size() > MAX_POINTS) {
        speedHistory.pop_front();
    }
    
    if (speed > maxSpeed * 0.8) {
        maxSpeed = speed * 1.2;
    }
}

void WaveformControl::Clear() {
    std::lock_guard<std::mutex> lock(mtx);
    speedHistory.clear();
}

void WaveformControl::Paint(HDC hdc) {
    RECT rc;
    GetClientRect(hWnd, &rc);

    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;

    HBRUSH hBgBrush = CreateSolidBrush(RGB(25, 30, 40));
    FillRect(hdc, &rc, hBgBrush);
    DeleteObject(hBgBrush);

    HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(45, 50, 60));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hGridPen);

    for (int i = 0; i <= 4; i++) {
        int y = (height * i) / 4;
        MoveToEx(hdc, 0, y, nullptr);
        LineTo(hdc, width, y);
    }

    for (int i = 0; i <= 5; i++) {
        int x = (width * i) / 5;
        MoveToEx(hdc, x, 0, nullptr);
        LineTo(hdc, x, height);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hGridPen);

    std::lock_guard<std::mutex> lock(mtx);
    
    if (speedHistory.size() < 2) {
        return;
    }

    double displayMax = maxSpeed;
    if (displayMax < 1) displayMax = 1;

    std::vector<POINT> points;
    std::vector<POINT> fillPoints;

    fillPoints.push_back({ 0, height - 1 });

    for (size_t i = 0; i < speedHistory.size(); i++) {
        double ratio = i / static_cast<double>(MAX_POINTS - 1);
        int x = static_cast<int>(ratio * width);
        double speedRatio = min(speedHistory[i] / displayMax, 1.0);
        int y = height - static_cast<int>(speedRatio * (height - 20)) - 10;
        
        points.push_back({ x, y });
        fillPoints.push_back({ x, y });
    }

    if (!fillPoints.empty()) {
        fillPoints.push_back({ fillPoints.back().x, height - 1 });
    }

    HPEN hLinePen = CreatePen(PS_SOLID, 2, RGB(80, 180, 255));
    hOldPen = (HPEN)SelectObject(hdc, hLinePen);

    Polyline(hdc, points.data(), static_cast<int>(points.size()));

    SelectObject(hdc, hOldPen);
    DeleteObject(hLinePen);

    HBRUSH hFillBrush = CreateSolidBrush(RGB(80, 180, 255));
    HPEN hNullPen = (HPEN)GetStockObject(NULL_PEN);
    SelectObject(hdc, hNullPen);
    SelectObject(hdc, hFillBrush);
    Polygon(hdc, fillPoints.data(), static_cast<int>(fillPoints.size()));

    SelectObject(hdc, hOldPen);
    DeleteObject(hFillBrush);

    HFONT hFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, RGB(150, 160, 180));
    SetBkMode(hdc, TRANSPARENT);

    std::wstring maxLabel = std::to_wstring(static_cast<int>(displayMax)) + L" Mbps";
    RECT labelRect = { 5, 5, 100, 25 };
    DrawText(hdc, maxLabel.c_str(), -1, &labelRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}
