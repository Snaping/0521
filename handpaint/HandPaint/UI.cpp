#include "UI.h"
#include "Canvas.h"
#include <commctrl.h>
#include <commdlg.h>

#pragma comment(lib, "comctl32.lib")

#ifndef IDC_TOOLBAR
#define IDC_TOOLBAR 100
#endif

#ifndef msctls_trackbar32
#define msctls_trackbar32 L"msctls_trackbar32"
#endif

#define BTN_W 56
#define BTN_H 26
#define CTRL_H 28
#define ROW_H 34
#define GAP 6

namespace hp {

struct AppState {
    Canvas* canvas = nullptr;
    StrokeStyle currentStyle;
    bool panMode = false;
    bool spaceHeld = false;
};

namespace UI {

static COLORREF g_currentColor = RGB(30, 30, 30);

bool Create(HWND hWndMain, UIControls& ctrls) {
    ctrls.hWndMain = hWndMain;
    HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(hWndMain, GWLP_HINSTANCE);

    ctrls.hWndStatus = CreateWindowEx(0, STATUSCLASSNAME, nullptr,
                                       WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                                       0, 0, 0, 0, hWndMain, nullptr,
                                       hInst, nullptr);
    int parts[2] = { 300, -1 };
    SendMessage(ctrls.hWndStatus, SB_SETPARTS, 2, (LPARAM)parts);
    SendMessage(ctrls.hWndStatus, SB_SETTEXT, 0, (LPARAM)L"Ready");

    ctrls.hWndBrushType = CreateWindowEx(0, WC_COMBOBOX, nullptr,
                                          WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                                          0, 0, 130, 220, hWndMain,
                                          (HMENU)ID_TOOLBAR_BRUSH_TYPE, hInst, nullptr);
    ComboBox_AddString(ctrls.hWndBrushType, L"Round");
    ComboBox_AddString(ctrls.hWndBrushType, L"Square");
    ComboBox_AddString(ctrls.hWndBrushType, L"Textured");
    ComboBox_SetCurSel(ctrls.hWndBrushType, 0);

    ctrls.hWndSmooth = CreateWindowEx(0, WC_COMBOBOX, nullptr,
                                       WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                                       0, 0, 140, 220, hWndMain,
                                       (HMENU)ID_TOOLBAR_SMOOTH, hInst, nullptr);
    ComboBox_AddString(ctrls.hWndSmooth, L"None");
    ComboBox_AddString(ctrls.hWndSmooth, L"Catmull-Rom");
    ComboBox_AddString(ctrls.hWndSmooth, L"Chaikin");
    ComboBox_AddString(ctrls.hWndSmooth, L"Schmidt");
    ComboBox_SetCurSel(ctrls.hWndSmooth, 1);

    ctrls.hWndSize = CreateWindowEx(0, msctls_trackbar32, nullptr,
                                     WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS | TBS_HORZ | WS_TABSTOP,
                                     0, 0, 140, 28, hWndMain,
                                     (HMENU)ID_TOOLBAR_SIZE, hInst, nullptr);
    SendMessage(ctrls.hWndSize, TBM_SETRANGE, TRUE, MAKELONG(1, 80));
    SendMessage(ctrls.hWndSize, TBM_SETPOS, TRUE, 6);
    SendMessage(ctrls.hWndSize, TBM_SETTICFREQ, 5, 0);

    ctrls.hWndColor = CreateWindowEx(0, WC_BUTTON, L"Color",
                                      WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                                      0, 0, 60, 26, hWndMain,
                                      (HMENU)ID_TOOLBAR_COLOR, hInst, nullptr);

    ctrls.hWndColorPreview = CreateWindowEx(0, WC_STATIC, nullptr,
                                              WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                                              0, 0, 26, 26, hWndMain, nullptr, hInst, nullptr);

    ctrls.hWndToolBar = CreateWindowEx(0, WC_STATIC, nullptr,
                                        WS_CHILD | WS_VISIBLE | SS_WHITERECT,
                                        0, 0, 0, 0, hWndMain, nullptr, hInst, nullptr);

    g_currentColor = RGB(30, 30, 30);
    return true;
}

void Destroy(UIControls& ctrls) {
}

void UpdateStatus(UIControls& ctrls, const wchar_t* text) {
    if (ctrls.hWndStatus) {
        SendMessage(ctrls.hWndStatus, SB_SETTEXT, 0, (LPARAM)text);
    }
}

void UpdateColorPreview(HWND hPreview, COLORREF color) {
    g_currentColor = color;
    InvalidateRect(hPreview, nullptr, TRUE);
}

bool PickColor(HWND hWndOwner, ColorARGB& color) {
    CHOOSECOLOR cc = {};
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = hWndOwner;
    cc.rgbResult = color.toRGB();
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    static COLORREF customColors[16] = {};
    cc.lpCustColors = customColors;
    if (ChooseColor(&cc)) {
        color = ColorARGB::fromRGB(cc.rgbResult, color.a);
        return true;
    }
    return false;
}

void OnCommand(UIControls& ctrls, AppState& state, int cmdId) {
    if (!state.canvas) return;
    Canvas* canvas = state.canvas;

    switch (cmdId) {
        case ID_TOOLBAR_UNDO:
            canvas->undo();
            InvalidateRect(ctrls.hWndMain, nullptr, FALSE);
            break;
        case ID_TOOLBAR_REDO:
            canvas->redo();
            InvalidateRect(ctrls.hWndMain, nullptr, FALSE);
            break;
        case ID_TOOLBAR_CLEAR:
            canvas->clear();
            InvalidateRect(ctrls.hWndMain, nullptr, FALSE);
            break;
        case ID_TOOLBAR_ZOOM_IN:
            canvas->zoomAt(1.25f, Vec2f(400, 300));
            InvalidateRect(ctrls.hWndMain, nullptr, FALSE);
            break;
        case ID_TOOLBAR_ZOOM_OUT:
            canvas->zoomAt(0.8f, Vec2f(400, 300));
            InvalidateRect(ctrls.hWndMain, nullptr, FALSE);
            break;
        case ID_TOOLBAR_ZOOM_RESET:
            canvas->setZoom(1.0f);
            canvas->setOffset(Vec2f(0, 0));
            InvalidateRect(ctrls.hWndMain, nullptr, FALSE);
            break;
        case ID_TOOLBAR_PAN_TOGGLE:
            state.panMode = !state.panMode;
            break;
        case ID_TOOLBAR_COLOR: {
            ColorARGB newColor = state.currentStyle.color;
            if (PickColor(ctrls.hWndMain, newColor)) {
                state.currentStyle.color = newColor;
                UpdateColorPreview(ctrls.hWndColorPreview, newColor.toRGB());
            }
            break;
        }
    }
}

} // namespace UI
} // namespace hp
