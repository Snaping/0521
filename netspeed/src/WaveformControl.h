#pragma once
#include "Common.h"

class WaveformControl {
public:
    WaveformControl();
    ~WaveformControl();

    void SetHWND(HWND hWnd) { this->hWnd = hWnd; }
    void AddPoint(double speed);
    void Clear();
    void SetMaxSpeed(double max) { maxSpeed = max; }
    
    void Paint(HDC hdc);

private:
    HWND hWnd;
    std::deque<double> speedHistory;
    double maxSpeed;
    std::mutex mtx;

    static const int MAX_POINTS = 100;
};
