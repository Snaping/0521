#pragma once
#ifndef HANDPAINT_UI_H
#define HANDPAINT_UI_H

#include "Common.h"
#include "Stroke.h"

namespace hp {

struct AppState;

struct UIControls {
    HWND hWndMain = nullptr;
    HWND hWndToolBar = nullptr;
    HWND hWndStatus = nullptr;

    HWND hWndBtnUndo = nullptr;
    HWND hWndBtnRedo = nullptr;
    HWND hWndBtnClear = nullptr;
    HWND hWndBtnZoomIn = nullptr;
    HWND hWndBtnZoomOut = nullptr;
    HWND hWndBtnZoomReset = nullptr;

    HWND hWndBrushType = nullptr;
    HWND hWndSmooth = nullptr;
    HWND hWndSize = nullptr;
    HWND hWndColor = nullptr;
    HWND hWndColorPreview = nullptr;
};

enum UICmdId {
    ID_TOOLBAR_BRUSH_TYPE = 1001,
    ID_TOOLBAR_SMOOTH,
    ID_TOOLBAR_SIZE,
    ID_TOOLBAR_COLOR,
    ID_TOOLBAR_UNDO,
    ID_TOOLBAR_REDO,
    ID_TOOLBAR_CLEAR,
    ID_TOOLBAR_ZOOM_IN,
    ID_TOOLBAR_ZOOM_OUT,
    ID_TOOLBAR_ZOOM_RESET,
    ID_TOOLBAR_PAN_TOGGLE,
};

namespace UI {

bool Create(HWND hWndMain, UIControls& ctrls);
void Destroy(UIControls& ctrls);
void UpdateStatus(UIControls& ctrls, const wchar_t* text);

void OnCommand(UIControls& ctrls, AppState& state, int cmdId);

bool PickColor(HWND hWndOwner, ColorARGB& color);

} // namespace UI
} // namespace hp

#endif
