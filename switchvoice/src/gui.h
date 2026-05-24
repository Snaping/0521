#pragma once

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <functional>

#include "audio_engine.h"

class Gui {
public:
    Gui(HINSTANCE hInstance);
    ~Gui();

    bool create(int width, int height);
    void show(int nCmdShow);
    void run();

    void setAudioEngine(AudioEngine* engine) { audioEngine_ = engine; }

private:
    static LRESULT CALLBACK windowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK pedalProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK knobProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

    void onPaint(HWND hWnd);
    void drawPedal(HDC hdc, const RECT& rect, const std::wstring& name, bool active, const COLORREF& color);
    void drawKnob(HDC hdc, const RECT& rect, int value, int minVal, int maxVal);
    void drawLED(HDC hdc, int x, int y, bool on);

    void registerCustomClasses();

    HINSTANCE hInstance_;
    HWND hWnd_;
    AudioEngine* audioEngine_;

    static const int PEDAL_COUNT = 6;
    static const int PEDAL_WIDTH = 100;
    static const int PEDAL_HEIGHT = 160;
    static const int PEDAL_SPACING = 20;

    static const int KNOB_SIZE = 80;
    static const int LED_SIZE = 12;

    struct Pedal {
        EffectPreset preset;
        std::wstring name;
        COLORREF color;
        bool active;
        HWND hWnd;
    };

    std::vector<Pedal> pedals_;

    int pitchValue_;
    bool isRunning_;

    static const int ID_PEDAL_BASE = 1000;
    static const int ID_KNOB_PITCH = 2000;
    static const int ID_BUTTON_START = 3000;
    static const int ID_BUTTON_STOP = 3001;

    WNDPROC originalKnobProc_;
};
