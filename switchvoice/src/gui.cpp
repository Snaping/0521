#include "gui.h"
#include <cmath>
#include <string>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef PI
#define PI M_PI
#endif

static const wchar_t* PEDAL_CLASS = L"SwitchVoicePedal";
static const wchar_t* KNOB_CLASS = L"SwitchVoiceKnob";
static const wchar_t* WINDOW_CLASS = L"SwitchVoiceWindow";

static Gui* g_gui = nullptr;

struct ControlData {
    int value;
    int minVal;
    int maxVal;
    bool dragging;
    int startY;
    int startValue;
};

Gui::Gui(HINSTANCE hInstance)
    : hInstance_(hInstance)
    , hWnd_(nullptr)
    , audioEngine_(nullptr)
    , pitchValue_(0)
    , isRunning_(false)
    , originalKnobProc_(nullptr)
{
    g_gui = this;
}

Gui::~Gui() = default;

void Gui::registerCustomClasses() {
    WNDCLASS wc = {};

    wc.lpfnWndProc = pedalProc;
    wc.hInstance = hInstance_;
    wc.lpszClassName = PEDAL_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_HAND);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    RegisterClass(&wc);

    wc = {};
    wc.lpfnWndProc = knobProc;
    wc.hInstance = hInstance_;
    wc.lpszClassName = KNOB_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_HAND);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    RegisterClass(&wc);
}

bool Gui::create(int width, int height) {
    INITCOMMONCONTROLSEX icc = {
        sizeof(INITCOMMONCONTROLSEX),
        ICC_STANDARD_CLASSES
    };
    InitCommonControlsEx(&icc);

    registerCustomClasses();

    WNDCLASS wc = {};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = hInstance_;
    wc.lpszClassName = WINDOW_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(30, 30, 35));
    wc.lpszMenuName = nullptr;
    RegisterClass(&wc);

    int totalWidth = PEDAL_COUNT * (PEDAL_WIDTH + PEDAL_SPACING) + PEDAL_SPACING + 200;
    int totalHeight = PEDAL_HEIGHT + 150;

    hWnd_ = CreateWindowEx(
        0, WINDOW_CLASS, L"SwitchVoice - Realtime Voice Changer",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, totalWidth, totalHeight,
        nullptr, nullptr, hInstance_, this);

    if (!hWnd_) return false;

    EffectPreset presets[] = {
        EffectPreset::Bypass, EffectPreset::Robot,
        EffectPreset::Chipmunk, EffectPreset::Monster,
        EffectPreset::Echo, EffectPreset::Reverb
    };

    const wchar_t* names[] = {
        L"BYPASS", L"ROBOT", L"CHIPMUNK",
        L"MONSTER", L"ECHO", L"REVERB"
    };

    COLORREF colors[] = {
        RGB(150, 150, 150),
        RGB(200, 150, 50),
        RGB(150, 100, 180),
        RGB(100, 150, 100),
        RGB(100, 150, 200),
        RGB(200, 100, 100)
    };

    int startX = (totalWidth - (PEDAL_COUNT * (PEDAL_WIDTH + PEDAL_SPACING) + PEDAL_SPACING)) / 2;
    int startY = 60;

    for (int i = 0; i < PEDAL_COUNT; ++i) {
        int x = startX + i * (PEDAL_WIDTH + PEDAL_SPACING);
        HWND pedal = CreateWindowEx(
            0, PEDAL_CLASS, nullptr,
            WS_CHILD | WS_VISIBLE,
            x, startY, PEDAL_WIDTH, PEDAL_HEIGHT,
            hWnd_, reinterpret_cast<HMENU>(ID_PEDAL_BASE + i),
            hInstance_, nullptr);

        Pedal p = {presets[i], names[i], colors[i], (i == 0), pedal};
        pedals_.push_back(p);
    }

    int knobX = (totalWidth - KNOB_SIZE) / 2 - 100;
    int knobY = startY + PEDAL_HEIGHT + 30;
    CreateWindowEx(
        0, KNOB_CLASS, nullptr,
        WS_CHILD | WS_VISIBLE,
        knobX, knobY, KNOB_SIZE, KNOB_SIZE,
        hWnd_, reinterpret_cast<HMENU>(ID_KNOB_PITCH),
        hInstance_, nullptr);

    CreateWindow(
        L"STATIC", L"PITCH",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        knobX, knobY + KNOB_SIZE + 5, KNOB_SIZE, 20,
        hWnd_, nullptr, hInstance_, nullptr);

    int buttonWidth = 100;
    int buttonHeight = 40;
    int buttonY = knobY + 10;

    CreateWindow(
        L"BUTTON", L"START",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        totalWidth / 2 - buttonWidth / 2, buttonY, buttonWidth, buttonHeight,
        hWnd_, reinterpret_cast<HMENU>(ID_BUTTON_START),
        hInstance_, nullptr);

    CreateWindow(
        L"BUTTON", L"STOP",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        totalWidth / 2 + buttonWidth / 2 + 20, buttonY, buttonWidth, buttonHeight,
        hWnd_, reinterpret_cast<HMENU>(ID_BUTTON_STOP),
        hInstance_, nullptr);

    return true;
}

void Gui::show(int nCmdShow) {
    ShowWindow(hWnd_, nCmdShow);
    UpdateWindow(hWnd_);
}

void Gui::run() {
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void Gui::drawPedal(HDC hdc, const RECT& rect, const std::wstring& name, bool active, const COLORREF& color) {
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;

    RECT bodyRect = rect;
    bodyRect.top += 20;
    bodyRect.left += 5;
    bodyRect.right -= 5;
    bodyRect.bottom -= 5;

    HBRUSH bodyBrush = CreateSolidBrush(active ? color : RGB(60, 60, 70));
    HPEN borderPen = CreatePen(PS_SOLID, 2, active ? RGB(255, 255, 255) : RGB(80, 80, 90));

    HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hdc, bodyBrush));
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, borderPen));

    RoundRect(hdc, bodyRect.left, bodyRect.top, bodyRect.right, bodyRect.bottom, 10, 10);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(bodyBrush);
    DeleteObject(borderPen);

    int ledX = rect.left + width / 2 - LED_SIZE / 2;
    int ledY = rect.top + 5;
    drawLED(hdc, ledX, ledY, active);

    RECT switchRect = bodyRect;
    switchRect.top += 15;
    switchRect.bottom = switchRect.top + 35;
    switchRect.left = bodyRect.left + 15;
    switchRect.right = bodyRect.right - 15;

    HBRUSH switchBrush = CreateSolidBrush(active ? RGB(80, 80, 90) : RGB(100, 100, 110));
    HBRUSH oldSwitchBrush = static_cast<HBRUSH>(SelectObject(hdc, switchBrush));
    RoundRect(hdc, switchRect.left, switchRect.top, switchRect.right, switchRect.bottom, 8, 8);
    SelectObject(hdc, oldSwitchBrush);
    DeleteObject(switchBrush);

    int knobX1 = bodyRect.left + width / 2 - 20;
    int knobY1 = switchRect.bottom + 20;
    int knobX2 = knobX1 + 40;
    int knobY2 = knobY1 + 40;

    HBRUSH knobBrush = CreateSolidBrush(RGB(50, 50, 60));
    HBRUSH oldKnobBrush = static_cast<HBRUSH>(SelectObject(hdc, knobBrush));
    Ellipse(hdc, knobX1, knobY1, knobX2, knobY2);
    SelectObject(hdc, oldKnobBrush);
    DeleteObject(knobBrush);

    HPEN linePen = CreatePen(PS_SOLID, 2, RGB(150, 150, 160));
    HPEN oldLinePen = static_cast<HPEN>(SelectObject(hdc, linePen));
    MoveToEx(hdc, (knobX1 + knobX2) / 2, (knobY1 + knobY2) / 2, nullptr);
    LineTo(hdc, (knobX1 + knobX2) / 2, knobY1 + 5);
    SelectObject(hdc, oldLinePen);
    DeleteObject(linePen);

    HFONT hFont = CreateFont(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, hFont));

    RECT textRect = bodyRect;
    textRect.top = knobY2 + 10;
    textRect.bottom = textRect.top + 25;

    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);
    DrawText(hdc, name.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    DeleteObject(hFont);

    if (active) {
        RECT highlightRect = bodyRect;
        highlightRect.top = bodyRect.bottom - 8;
        highlightRect.bottom = bodyRect.bottom + 2;
        highlightRect.left = bodyRect.left + 10;
        highlightRect.right = bodyRect.right - 10;

        HBRUSH hlBrush = CreateSolidBrush(RGB(255, 220, 0));
        HBRUSH oldHlBrush = static_cast<HBRUSH>(SelectObject(hdc, hlBrush));
        RoundRect(hdc, highlightRect.left, highlightRect.top, highlightRect.right, highlightRect.bottom, 5, 5);
        SelectObject(hdc, oldHlBrush);
        DeleteObject(hlBrush);
    }
}

void Gui::drawKnob(HDC hdc, const RECT& rect, int value, int minVal, int maxVal) {
    int cx = (rect.left + rect.right) / 2;
    int cy = (rect.top + rect.bottom) / 2;
    int radius = (rect.right - rect.left) / 2 - 5;

    HBRUSH bgBrush = CreateSolidBrush(RGB(50, 50, 60));
    HBRUSH oldBgBrush = static_cast<HBRUSH>(SelectObject(hdc, bgBrush));
    Ellipse(hdc, rect.left + 2, rect.top + 2, rect.right - 2, rect.bottom - 2);
    SelectObject(hdc, oldBgBrush);
    DeleteObject(bgBrush);

    int range = maxVal - minVal;
    double angle = -PI / 4 + (static_cast<double>(value - minVal) / range) * (3 * PI / 2);

    int lineLen = radius - 8;
    int lineEndX = cx + static_cast<int>(std::cos(angle) * lineLen);
    int lineEndY = cy + static_cast<int>(std::sin(angle) * lineLen);

    HPEN linePen = CreatePen(PS_SOLID, 3, RGB(255, 220, 0));
    HPEN oldLinePen = static_cast<HPEN>(SelectObject(hdc, linePen));
    MoveToEx(hdc, cx, cy, nullptr);
    LineTo(hdc, lineEndX, lineEndY);
    SelectObject(hdc, oldLinePen);
    DeleteObject(linePen);

    HBRUSH centerBrush = CreateSolidBrush(RGB(80, 80, 90));
    HBRUSH oldCenterBrush = static_cast<HBRUSH>(SelectObject(hdc, centerBrush));
    Ellipse(hdc, cx - 8, cy - 8, cx + 8, cy + 8);
    SelectObject(hdc, oldCenterBrush);
    DeleteObject(centerBrush);

    HFONT hFont = CreateFont(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, hFont));

    SetTextColor(hdc, RGB(200, 200, 200));
    SetBkMode(hdc, TRANSPARENT);

    std::wstring valueStr = (value > 0 ? L"+" : L"") + std::to_wstring(value) + L" st";
    RECT valueRect = {rect.left, rect.bottom - 18, rect.right, rect.bottom};
    DrawText(hdc, valueStr.c_str(), -1, &valueRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    DeleteObject(hFont);
}

void Gui::drawLED(HDC hdc, int x, int y, bool on) {
    HBRUSH ledBrush = CreateSolidBrush(on ? RGB(255, 50, 50) : RGB(80, 80, 80));
    HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hdc, ledBrush));
    Ellipse(hdc, x, y, x + LED_SIZE, y + LED_SIZE);
    SelectObject(hdc, oldBrush);
    DeleteObject(ledBrush);

    if (on) {
        HBRUSH glowBrush = CreateSolidBrush(RGB(255, 100, 100));
        HBRUSH oldGlowBrush = static_cast<HBRUSH>(SelectObject(hdc, glowBrush));
        Ellipse(hdc, x - 2, y - 2, x + LED_SIZE + 2, y + LED_SIZE + 2);
        SelectObject(hdc, oldGlowBrush);
        DeleteObject(glowBrush);

        ledBrush = CreateSolidBrush(RGB(255, 50, 50));
        oldBrush = static_cast<HBRUSH>(SelectObject(hdc, ledBrush));
        Ellipse(hdc, x, y, x + LED_SIZE, y + LED_SIZE);
        SelectObject(hdc, oldBrush);
        DeleteObject(ledBrush);
    }
}

void Gui::onPaint(HWND hWnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    RECT clientRect;
    GetClientRect(hWnd, &clientRect);

    HBRUSH bgBrush = CreateSolidBrush(RGB(30, 30, 35));
    FillRect(hdc, &clientRect, bgBrush);
    DeleteObject(bgBrush);

    HFONT titleFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Impact");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, titleFont));

    SetTextColor(hdc, RGB(255, 220, 0));
    SetBkMode(hdc, TRANSPARENT);

    RECT titleRect = {0, 10, clientRect.right, 50};
    DrawText(hdc, L"SWITCH VOICE", -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, oldFont);
    DeleteObject(titleFont);

    for (size_t i = 0; i < pedals_.size(); ++i) {
        RECT rect;
        GetClientRect(pedals_[i].hWnd, &rect);
        MapWindowPoints(pedals_[i].hWnd, hWnd, reinterpret_cast<POINT*>(&rect), 2);

        HDC pedalDC = GetDC(pedals_[i].hWnd);
        drawPedal(pedalDC, rect, pedals_[i].name, pedals_[i].active, pedals_[i].color);
        ReleaseDC(pedals_[i].hWnd, pedalDC);
    }

    HWND knobHwnd = GetDlgItem(hWnd, ID_KNOB_PITCH);
    if (knobHwnd) {
        RECT knobRect;
        GetClientRect(knobHwnd, &knobRect);
        HDC knobDC = GetDC(knobHwnd);
        drawKnob(knobDC, knobRect, pitchValue_, -12, 12);
        ReleaseDC(knobHwnd, knobDC);
    }

    int ledX = clientRect.right / 2 - LED_SIZE / 2;
    int ledY = 130;
    drawLED(hdc, ledX, ledY, isRunning_);

    EndPaint(hWnd, &ps);
}

LRESULT CALLBACK Gui::windowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }

    Gui* gui = reinterpret_cast<Gui*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    if (!gui) return DefWindowProc(hWnd, msg, wParam, lParam);

    switch (msg) {
        case WM_PAINT:
            gui->onPaint(hWnd);
            return 0;

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id >= ID_PEDAL_BASE && id < ID_PEDAL_BASE + PEDAL_COUNT) {
                int idx = id - ID_PEDAL_BASE;
                for (int i = 0; i < PEDAL_COUNT; ++i) {
                    gui->pedals_[i].active = (i == idx);
                }
                if (gui->audioEngine_) {
                    gui->audioEngine_->getEffects().setPreset(gui->pedals_[idx].preset);
                }
                InvalidateRect(hWnd, nullptr, TRUE);
            } else if (id == ID_BUTTON_START) {
                if (gui->audioEngine_ && !gui->isRunning_) {
                    gui->audioEngine_->start();
                    gui->isRunning_ = true;
                    InvalidateRect(hWnd, nullptr, TRUE);
                }
            } else if (id == ID_BUTTON_STOP) {
                if (gui->audioEngine_ && gui->isRunning_) {
                    gui->audioEngine_->stop();
                    gui->isRunning_ = false;
                    InvalidateRect(hWnd, nullptr, TRUE);
                }
            }
            return 0;
        }

        case WM_VSCROLL: {
            HWND knobHwnd = GetDlgItem(hWnd, ID_KNOB_PITCH);
            if (knobHwnd) {
                InvalidateRect(knobHwnd, nullptr, TRUE);
            }
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}

LRESULT CALLBACK Gui::pedalProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Gui* gui = g_gui;
    if (!gui) return DefWindowProc(hWnd, msg, wParam, lParam);

    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            RECT rect;
            GetClientRect(hWnd, &rect);

            int id = GetDlgCtrlID(hWnd);
            int idx = id - ID_PEDAL_BASE;
            if (idx >= 0 && idx < PEDAL_COUNT) {
                gui->drawPedal(hdc, rect, gui->pedals_[idx].name,
                               gui->pedals_[idx].active, gui->pedals_[idx].color);
            }

            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int id = GetDlgCtrlID(hWnd);
            SendMessage(GetParent(hWnd), WM_COMMAND, id, 0);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        default:
            return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}

LRESULT CALLBACK Gui::knobProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Gui* gui = g_gui;
    if (!gui) return DefWindowProc(hWnd, msg, wParam, lParam);

    ControlData* data = reinterpret_cast<ControlData*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));

    if (msg == WM_CREATE) {
        data = new ControlData();
        data->value = 0;
        data->minVal = -12;
        data->maxVal = 12;
        data->dragging = false;
        data->startY = 0;
        data->startValue = 0;
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(data));
    }

    if (!data) return DefWindowProc(hWnd, msg, wParam, lParam);

    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            RECT rect;
            GetClientRect(hWnd, &rect);
            gui->drawKnob(hdc, rect, data->value, data->minVal, data->maxVal);
            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            data->dragging = true;
            POINTS pt = MAKEPOINTS(lParam);
            data->startY = pt.y;
            data->startValue = data->value;
            SetCapture(hWnd);
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (data->dragging) {
                POINTS pt = MAKEPOINTS(lParam);
                int y = pt.y;
                int delta = data->startY - y;
                int newValue = data->startValue + delta / 5;
                newValue = std::clamp(newValue, data->minVal, data->maxVal);
                if (newValue != data->value) {
                    data->value = newValue;
                    gui->pitchValue_ = newValue;
                    if (gui->audioEngine_) {
                        gui->audioEngine_->getEffects().setPitchSemi(newValue);
                    }
                    InvalidateRect(hWnd, nullptr, TRUE);
                }
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            data->dragging = false;
            ReleaseCapture();
            return 0;
        }

        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
            data->value = std::clamp(data->value + delta, data->minVal, data->maxVal);
            gui->pitchValue_ = data->value;
            if (gui->audioEngine_) {
                gui->audioEngine_->getEffects().setPitchSemi(data->value);
            }
            InvalidateRect(hWnd, nullptr, TRUE);
            return 0;
        }

        case WM_DESTROY:
            delete data;
            return 0;

        case WM_ERASEBKGND:
            return 1;

        default:
            return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}
