#include "Common.h"
#include "Canvas.h"
#include "Input.h"
#include "UI.h"
#include "Stroke.h"
#include "Smoothing.h"
#include <commctrl.h>
#include <windowsx.h>

#pragma comment(lib, "comctl32.lib")

using namespace hp;

static const wchar_t* CLASS_NAME = L"HandPaintMainWnd";

#define BTN_W 56
#define BTN_H 26
#define ROW1_H 34
#define ROW2_H 34
#define GAP 6
#define MARGIN 8

struct AppStateEx {
    Canvas canvas;
    UIControls ui;
    InputState input;
    StrokeStyle currentStyle;
    bool spaceHeld = false;
    bool panning = false;
    Vec2f panStart = {0, 0};
    Vec2f offsetStart = {0, 0};
    int canvasWidth = 2400;
    int canvasHeight = 1800;
};

static AppStateEx* g_app = nullptr;

static LRESULT CALLBACK ColorPreviewWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rc;
        GetClientRect(hWnd, &rc);
        if (g_app) {
            HBRUSH hBrush = CreateSolidBrush(g_app->currentStyle.color.toRGB());
            FillRect(hdc, &rc, hBrush);
            HPEN hPen = CreatePen(PS_SOLID, 1, GetSysColor(COLOR_3DSHADOW));
            HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
            Rectangle(hdc, rc.left, rc.top, rc.right - 1, rc.bottom - 1);
            SelectObject(hdc, hOldPen);
            DeleteObject(hPen);
            DeleteObject(hBrush);
        }
        EndPaint(hWnd, &ps);
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

static void UpdateLayout(HWND hWnd, AppStateEx* app) {
    RECT rcClient;
    GetClientRect(hWnd, &rcClient);
    int clientW = rcClient.right - rcClient.left;
    int clientH = rcClient.bottom - rcClient.top;

    int y = 4;

    int x = MARGIN;
    MoveWindow(app->ui.hWndBtnUndo,       x, y, BTN_W, BTN_H, TRUE); x += BTN_W + GAP;
    MoveWindow(app->ui.hWndBtnRedo,       x, y, BTN_W, BTN_H, TRUE); x += BTN_W + GAP;
    MoveWindow(app->ui.hWndBtnClear,      x, y, BTN_W, BTN_H, TRUE); x += BTN_W + GAP * 2;
    MoveWindow(app->ui.hWndBtnZoomIn,     x, y, BTN_W, BTN_H, TRUE); x += BTN_W + GAP;
    MoveWindow(app->ui.hWndBtnZoomOut,    x, y, BTN_W, BTN_H, TRUE); x += BTN_W + GAP;
    MoveWindow(app->ui.hWndBtnZoomReset,  x, y, BTN_W + 8, BTN_H, TRUE);

    y += ROW1_H;

    x = MARGIN;
    MoveWindow(app->ui.hWndBrushType,  x, y + 2, 130, 220, TRUE); x += 130 + GAP;
    MoveWindow(app->ui.hWndSmooth,     x, y + 2, 140, 220, TRUE); x += 140 + GAP;
    MoveWindow(app->ui.hWndSize,       x, y + 2, 140, 28,  TRUE); x += 140 + GAP;
    MoveWindow(app->ui.hWndColor,      x, y + 3, 60, BTN_H, TRUE); x += 60 + GAP;
    MoveWindow(app->ui.hWndColorPreview, x, y + 3, 26, 26, TRUE);

    int canvasTop = y + ROW2_H;
    int canvasBottom = clientH - 24;
    int canvasH = canvasBottom - canvasTop;

    MoveWindow(app->ui.hWndStatus, 0, clientH - 24, clientW, 24, TRUE);

    RectF viewport(0.f, (float)canvasTop, (float)clientW, (float)canvasH);
    app->canvas.setViewport(viewport);
}

static LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppStateEx* app = (AppStateEx*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

    switch (msg) {
        case WM_NCCREATE: {
            app = new AppStateEx();
            app->currentStyle.baseSize = 6.f;
            app->currentStyle.color = ColorARGB(255, 30, 30, 30);
            app->currentStyle.flow = 0.85f;
            app->currentStyle.softness = 0.55f;
            app->currentStyle.alphaBlend = true;
            app->currentStyle.sizeVariation = 0.65f;
            app->currentStyle.spacing = 0.25f;
            app->currentStyle.brushType = BrushType::Round;
            g_app = app;
            SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)app);
            return DefWindowProc(hWnd, msg, wParam, lParam);
        }

        case WM_CREATE: {
            if (!app) return -1;
            if (!app->canvas.create(app->canvasWidth, app->canvasHeight)) return -1;

            UI::Create(hWnd, app->ui);

            HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hWnd, GWLP_HINSTANCE);

            app->ui.hWndBtnUndo = CreateWindowEx(0, WC_BUTTON, L"Undo",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                0, 0, BTN_W, BTN_H, hWnd, (HMENU)ID_TOOLBAR_UNDO, hInst, nullptr);
            app->ui.hWndBtnRedo = CreateWindowEx(0, WC_BUTTON, L"Redo",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                0, 0, BTN_W, BTN_H, hWnd, (HMENU)ID_TOOLBAR_REDO, hInst, nullptr);
            app->ui.hWndBtnClear = CreateWindowEx(0, WC_BUTTON, L"Clear",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                0, 0, BTN_W, BTN_H, hWnd, (HMENU)ID_TOOLBAR_CLEAR, hInst, nullptr);
            app->ui.hWndBtnZoomIn = CreateWindowEx(0, WC_BUTTON, L"Zoom +",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                0, 0, BTN_W, BTN_H, hWnd, (HMENU)ID_TOOLBAR_ZOOM_IN, hInst, nullptr);
            app->ui.hWndBtnZoomOut = CreateWindowEx(0, WC_BUTTON, L"Zoom -",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                0, 0, BTN_W, BTN_H, hWnd, (HMENU)ID_TOOLBAR_ZOOM_OUT, hInst, nullptr);
            app->ui.hWndBtnZoomReset = CreateWindowEx(0, WC_BUTTON, L"Reset",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                0, 0, BTN_W + 8, BTN_H, hWnd, (HMENU)ID_TOOLBAR_ZOOM_RESET, hInst, nullptr);

            SetWindowLongPtr(app->ui.hWndColorPreview, GWLP_WNDPROC, (LONG_PTR)ColorPreviewWndProc);

            UpdateLayout(hWnd, app);
            return 0;
        }

        case WM_SIZE: {
            if (!app) return 0;
            UpdateLayout(hWnd, app);
            InvalidateRect(hWnd, nullptr, FALSE);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            if (app) {
                RECT rcTool = { 0, 0, 0, 0 };
                GetClientRect(hWnd, &rcTool);
                rcTool.bottom = ROW1_H + ROW2_H;
                HBRUSH hBrush = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
                FillRect(hdc, &rcTool, hBrush);
                DeleteObject(hBrush);
                app->canvas.blit(hdc);
            }
            EndPaint(hWnd, &ps);
            return 0;
        }

        case WM_POINTERDOWN:
        case WM_POINTERUPDATE:
        case WM_POINTERUP: {
            if (!app) return DefWindowProc(hWnd, msg, wParam, lParam);

            POINTER_INFO pi = {};
            if (!GetPointerInfo(GET_POINTERID_WPARAM(wParam), &pi))
                return DefWindowProc(hWnd, msg, wParam, lParam);

            POINTER_INPUT_TYPE ptype = pi.pointerType;
            Vec2f screenPt((float)(short)GET_X_LPARAM(lParam), (float)(short)GET_Y_LPARAM(lParam));
            Vec2f canvasPt = app->canvas.screenToCanvas(screenPt);
            uint32_t ts = GetMessageTime();

            bool wantPan = app->spaceHeld || (ptype == PT_MOUSE && (wParam & MK_MBUTTON));

            if (msg == WM_POINTERDOWN) {
                if (wantPan || (ptype == PT_MOUSE && (wParam & MK_MBUTTON))) {
                    app->panning = true;
                    app->panStart = screenPt;
                    app->offsetStart = app->canvas.offset();
                    return 0;
                }

                float pressure = 0.5f;
                if (ptype == PT_PEN) {
                    POINTER_PEN_INFO penInfo = {};
                    if (GetPointerPenInfo(GET_POINTERID_WPARAM(wParam), &penInfo)) {
                        pressure = penInfo.pressure / 32767.0f;
                        if (pressure < 0.001f) pressure = 0.5f;
                    }
                } else if (ptype == PT_TOUCH) {
                    pressure = 0.6f;
                }

                app->input.lastPos = canvasPt;
                app->input.lastTimestamp = ts;
                app->input.lastPressure = pressure;
                app->input.isDown = true;
                app->input.device = (ptype == PT_PEN) ? InputDevice::Stylus :
                                     (ptype == PT_TOUCH) ? InputDevice::Touch : InputDevice::Mouse;

                InputPoint ip(canvasPt, pressure, ts);
                app->canvas.beginStroke(app->currentStyle);
                app->canvas.addPointToCurrentStroke(ip);
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            else if (msg == WM_POINTERUPDATE) {
                if (app->panning) {
                    Vec2f delta = screenPt - app->panStart;
                    app->canvas.setOffset(app->offsetStart + delta);
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                }
                if (!app->input.isDown) return DefWindowProc(hWnd, msg, wParam, lParam);

                float pressure = 0.5f;
                if (ptype == PT_PEN) {
                    POINTER_PEN_INFO penInfo = {};
                    if (GetPointerPenInfo(GET_POINTERID_WPARAM(wParam), &penInfo)) {
                        pressure = penInfo.pressure / 32767.0f;
                        if (pressure < 0.001f) pressure = 0.5f;
                    }
                } else if (ptype == PT_TOUCH) {
                    pressure = 0.6f;
                }

                float dist = (canvasPt - app->input.lastPos).length();
                uint32_t dt = ts - app->input.lastTimestamp;
                pressure = computeSpeedPressure(dist, dt, pressure);

                app->input.lastPos = canvasPt;
                app->input.lastTimestamp = ts;
                app->input.lastPressure = pressure;

                InputPoint ip(canvasPt, pressure, ts);
                app->canvas.addPointToCurrentStroke(ip);
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            else if (msg == WM_POINTERUP) {
                if (app->panning) {
                    app->panning = false;
                    return 0;
                }
                if (app->input.isDown) {
                    app->input.isDown = false;
                    InputPoint ip(canvasPt, app->input.lastPressure, ts);
                    app->canvas.endStroke();
                    InvalidateRect(hWnd, nullptr, FALSE);
                }
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            if (!app) return 0;
            SetCapture(hWnd);
            Vec2f screenPt((float)(short)GET_X_LPARAM(lParam), (float)(short)GET_Y_LPARAM(lParam));
            Vec2f canvasPt = app->canvas.screenToCanvas(screenPt);
            uint32_t ts = GetMessageTime();

            if (app->spaceHeld) {
                app->panning = true;
                app->panStart = screenPt;
                app->offsetStart = app->canvas.offset();
                return 0;
            }

            float pressure = 0.5f;
            app->input.lastPos = canvasPt;
            app->input.lastTimestamp = ts;
            app->input.lastPressure = pressure;
            app->input.isDown = true;
            app->input.device = InputDevice::Mouse;

            InputPoint ip(canvasPt, pressure, ts);
            app->canvas.beginStroke(app->currentStyle);
            app->canvas.addPointToCurrentStroke(ip);
            InvalidateRect(hWnd, nullptr, FALSE);
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (!app) return 0;

            Vec2f screenPt((float)(short)GET_X_LPARAM(lParam), (float)(short)GET_Y_LPARAM(lParam));

            if (app->panning) {
                Vec2f delta = screenPt - app->panStart;
                app->canvas.setOffset(app->offsetStart + delta);
                InvalidateRect(hWnd, nullptr, FALSE);
                return 0;
            }
            if (!app->input.isDown) return 0;

            Vec2f canvasPt = app->canvas.screenToCanvas(screenPt);
            uint32_t ts = GetMessageTime();
            float dist = (canvasPt - app->input.lastPos).length();
            uint32_t dt = ts - app->input.lastTimestamp;
            float pressure = computeSpeedPressure(dist, dt, app->input.lastPressure);

            app->input.lastPos = canvasPt;
            app->input.lastTimestamp = ts;
            app->input.lastPressure = pressure;

            InputPoint ip(canvasPt, pressure, ts);
            app->canvas.addPointToCurrentStroke(ip);
            InvalidateRect(hWnd, nullptr, FALSE);
            return 0;
        }

        case WM_LBUTTONUP: {
            if (!app) return 0;
            if (app->panning) { app->panning = false; return 0; }
            if (app->input.isDown) {
                ReleaseCapture();
                app->input.isDown = false;
                app->canvas.endStroke();
                InvalidateRect(hWnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSEWHEEL: {
            if (!app) return 0;
            short delta = GET_WHEEL_DELTA_WPARAM(wParam);
            POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(hWnd, &pt);
            Vec2f screenPt((float)pt.x, (float)pt.y);
            float factor = (delta > 0) ? 1.15f : 1.0f / 1.15f;
            app->canvas.zoomAt(factor, screenPt);
            InvalidateRect(hWnd, nullptr, FALSE);
            return 0;
        }

        case WM_KEYDOWN: {
            if (!app) return 0;
            switch (wParam) {
                case VK_SPACE:
                    app->spaceHeld = true;
                    SetCursor(LoadCursor(nullptr, IDC_SIZEALL));
                    return 0;
                case 'Z':
                    if (GetKeyState(VK_CONTROL) & 0x8000) {
                        app->canvas.undo();
                        InvalidateRect(hWnd, nullptr, FALSE);
                    }
                    return 0;
                case 'Y':
                    if (GetKeyState(VK_CONTROL) & 0x8000) {
                        app->canvas.redo();
                        InvalidateRect(hWnd, nullptr, FALSE);
                    }
                    return 0;
                case VK_ESCAPE:
                    if (app->input.isDown) {
                        app->canvas.cancelStroke();
                        app->input.isDown = false;
                        InvalidateRect(hWnd, nullptr, FALSE);
                    }
                    return 0;
            }
            return 0;
        }

        case WM_KEYUP: {
            if (!app) return 0;
            if (wParam == VK_SPACE) {
                app->spaceHeld = false;
                SetCursor(LoadCursor(nullptr, IDC_ARROW));
            }
            return 0;
        }

        case WM_COMMAND: {
            if (!app) return 0;
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            switch (id) {
                case ID_TOOLBAR_UNDO:
                    app->canvas.undo();
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                case ID_TOOLBAR_REDO:
                    app->canvas.redo();
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                case ID_TOOLBAR_CLEAR:
                    app->canvas.clear();
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                case ID_TOOLBAR_ZOOM_IN:
                    app->canvas.zoomAt(1.25f, Vec2f(400, 300));
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                case ID_TOOLBAR_ZOOM_OUT:
                    app->canvas.zoomAt(0.8f, Vec2f(400, 300));
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                case ID_TOOLBAR_ZOOM_RESET:
                    app->canvas.setZoom(1.0f);
                    app->canvas.setOffset(Vec2f(0, 0));
                    InvalidateRect(hWnd, nullptr, FALSE);
                    return 0;
                case ID_TOOLBAR_PAN_TOGGLE:
                    app->spaceHeld = !app->spaceHeld;
                    return 0;
                case ID_TOOLBAR_COLOR: {
                    ColorARGB newColor = app->currentStyle.color;
                    if (UI::PickColor(hWnd, newColor)) {
                        app->currentStyle.color = newColor;
                        InvalidateRect(app->ui.hWndColorPreview, nullptr, TRUE);
                    }
                    return 0;
                }
                case ID_TOOLBAR_BRUSH_TYPE:
                    if (code == CBN_SELCHANGE) {
                        int sel = ComboBox_GetCurSel(app->ui.hWndBrushType);
                        app->currentStyle.brushType = (BrushType)sel;
                    }
                    return 0;
                case ID_TOOLBAR_SMOOTH:
                    if (code == CBN_SELCHANGE) {
                        int sel = ComboBox_GetCurSel(app->ui.hWndSmooth);
                        app->canvas.smoothingMethod = (SmoothingMethod)sel;
                    }
                    return 0;
            }
            return 0;
        }

        case WM_HSCROLL: {
            if (!app) return 0;
            if ((HWND)lParam == app->ui.hWndSize) {
                int pos = (int)SendMessage(app->ui.hWndSize, TBM_GETPOS, 0, 0);
                app->currentStyle.baseSize = (float)pos;
                wchar_t buf[64];
                swprintf_s(buf, L"Size: %d px", pos);
                UI::UpdateStatus(app->ui, buf);
            }
            return 0;
        }

        case WM_DESTROY: {
            if (app) {
                app->canvas.destroy();
                UI::Destroy(app->ui);
                delete app;
                g_app = nullptr;
            }
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = MainWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = sizeof(LONG_PTR);
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = CLASS_NAME;
    wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);

    if (!RegisterClassEx(&wc)) {
        MessageBox(nullptr, L"Register window class failed", L"Error", MB_ICONERROR);
        return 1;
    }

    HWND hWnd = CreateWindowEx(
        0, CLASS_NAME, L"HandPaint",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd) {
        MessageBox(nullptr, L"Create window failed", L"Error", MB_ICONERROR);
        return 1;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
