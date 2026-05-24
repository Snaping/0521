#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "windowscodecs.lib")

#include <windows.h>
#include <gdiplus.h>
#include <wincodec.h>
#include <commctrl.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <memory>

#include "Frame.h"
#include "GifDecoder.h"
#include "GifEncoder.h"
#include "FrameEditor.h"
#include "FrameOptimizer.h"
#include "PngExporter.h"
#include "TimelineControl.h"
#include "resource.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")

static const int PREVIEW_WIDTH = 400;
static const int PREVIEW_HEIGHT = 300;
static const int CONTROL_PANEL_HEIGHT = 60;
static const int TIMELINE_HEIGHT = 150;

static HINSTANCE g_hInstance = nullptr;
static HWND g_hwndMain = nullptr;
static HWND g_hwndPreview = nullptr;
static HWND g_hwndToolbar = nullptr;
static HWND g_hwndStatus = nullptr;
static HWND g_hwndDelayEdit = nullptr;
static HWND g_hwndLoopCountEdit = nullptr;

static GifDecoder g_decoder;
static FrameEditor g_editor;
static FrameOptimizer g_optimizer;
static GifEncoder g_encoder;
static PngExporter g_exporter;
static TimelineControl g_timeline;

static Gdiplus::Bitmap* g_pPreviewBitmap = nullptr;
static size_t g_selectedFrame = 0;
static bool g_isPlaying = false;
static UINT_PTR g_playTimer = 0;
static size_t g_playIndex = 0;

static std::wstring g_currentFilePath;

void UpdatePreview() {
    if (g_pPreviewBitmap) {
        delete g_pPreviewBitmap;
        g_pPreviewBitmap = nullptr;
    }

    if (g_decoder.IsLoaded() && g_selectedFrame < g_decoder.GetFrameCount()) {
        Gdiplus::Bitmap* fullFrame = g_decoder.GetFullFrame(g_selectedFrame);
        if (fullFrame) {
            g_pPreviewBitmap = new Gdiplus::Bitmap(
                fullFrame->GetWidth(), fullFrame->GetHeight(), PixelFormat32bppARGB);

            Gdiplus::Graphics graphics(g_pPreviewBitmap);
            graphics.DrawImage(fullFrame, 0, 0);
        }
    }

    InvalidateRect(g_hwndPreview, nullptr, TRUE);
}

void UpdateFrameInfo() {
    if (!g_decoder.IsLoaded()) return;

    Frame* frame = g_editor.GetFrame(g_selectedFrame);
    if (frame) {
        wchar_t delayStr[16];
        swprintf_s(delayStr, L"%u", frame->delay);
        SetWindowTextW(g_hwndDelayEdit, delayStr);
    }

    const GifMetadata& meta = g_decoder.GetMetadata();
    wchar_t loopStr[16];
    swprintf_s(loopStr, L"%u", meta.loopCount);
    SetWindowTextW(g_hwndLoopCountEdit, loopStr);

    wchar_t statusText[256];
    swprintf_s(statusText, L"Frame %zu of %zu | Size: %ux%u | Loop: %u",
        g_selectedFrame + 1, g_decoder.GetFrameCount(),
        meta.width, meta.height, meta.loopCount);
    SetWindowTextW(g_hwndStatus, statusText);
}

void RefreshAll() {
    g_timeline.RefreshThumbnails();
    UpdatePreview();
    UpdateFrameInfo();
}

void OpenGifFile() {
    wchar_t filePath[MAX_PATH] = {0};

    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwndMain;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"GIF Files (*.gif)\0*.gif\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        if (g_decoder.Load(filePath)) {
            g_currentFilePath = filePath;
            g_editor.SetFrames(&g_decoder.GetFrames(), const_cast<GifMetadata*>(&g_decoder.GetMetadata()));
            g_selectedFrame = 0;
            g_timeline.SetFrames(&g_decoder);
            g_timeline.SelectFrame(0);
            RefreshAll();
        } else {
            MessageBoxW(g_hwndMain, L"Failed to load GIF file.", L"Error", MB_OK | MB_ICONERROR);
        }
    }
}

void SaveGifFile() {
    if (!g_decoder.IsLoaded()) {
        MessageBoxW(g_hwndMain, L"No GIF loaded.", L"Error", MB_OK | MB_ICONWARNING);
        return;
    }

    wchar_t filePath[MAX_PATH] = {0};

    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwndMain;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"GIF Files (*.gif)\0*.gif\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_OVERWRITEPROMPT;
    ofn.lpstrDefExt = L"gif";

    if (GetSaveFileNameW(&ofn)) {
        if (g_encoder.Save(filePath, g_decoder.GetFrames(), g_decoder.GetMetadata())) {
            MessageBoxW(g_hwndMain, L"GIF saved successfully!", L"Success", MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBoxW(g_hwndMain, L"Failed to save GIF.", L"Error", MB_OK | MB_ICONERROR);
        }
    }
}

void ExportPng() {
    if (!g_decoder.IsLoaded()) {
        MessageBoxW(g_hwndMain, L"No GIF loaded.", L"Error", MB_OK | MB_ICONWARNING);
        return;
    }

    BROWSEINFOW bi = {0};
    bi.hwndOwner = g_hwndMain;
    bi.lpszTitle = L"Select directory to export PNG frames";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (pidl) {
        wchar_t folderPath[MAX_PATH] = {0};
        if (SHGetPathFromIDListW(pidl, folderPath)) {
            if (g_exporter.ExportAllFrames(folderPath, g_decoder.GetFrames())) {
                MessageBoxW(g_hwndMain, L"PNG frames exported successfully!", L"Success", MB_OK | MB_ICONINFORMATION);
            } else {
                MessageBoxW(g_hwndMain, L"Failed to export PNG frames.", L"Error", MB_OK | MB_ICONERROR);
            }
        }
        CoTaskMemFree(pidl);
    }
}

void OptimizeGif() {
    if (!g_decoder.IsLoaded()) {
        MessageBoxW(g_hwndMain, L"No GIF loaded.", L"Error", MB_OK | MB_ICONWARNING);
        return;
    }

    FrameOptimizer::OptimizationResult result;
    if (g_optimizer.OptimizeFrameList(g_decoder.GetFrames(), &result)) {
        wchar_t msg[256];
        swprintf_s(msg,
            L"Optimization complete!\nReduction: %.2f%%\nOriginal: %zu pixels\nReduced: %zu pixels",
            result.reductionRatio * 100.0,
            result.totalOriginalPixels,
            result.totalReducedPixels);
        MessageBoxW(g_hwndMain, msg, L"Optimization Complete", MB_OK | MB_ICONINFORMATION);
        RefreshAll();
    } else {
        MessageBoxW(g_hwndMain, L"Optimization failed.", L"Error", MB_OK | MB_ICONERROR);
    }
}

void AddFrame() {
    if (!g_decoder.IsLoaded()) {
        MessageBoxW(g_hwndMain, L"No GIF loaded.", L"Error", MB_OK | MB_ICONWARNING);
        return;
    }

    wchar_t filePath[MAX_PATH] = {0};
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwndMain;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Image Files (*.png;*.bmp;*.jpg;*.gif)\0*.png;*.bmp;*.jpg;*.gif\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        if (g_editor.AddFrameFromFile(g_selectedFrame + 1, filePath)) {
            RefreshAll();
        } else {
            MessageBoxW(g_hwndMain, L"Failed to add frame.", L"Error", MB_OK | MB_ICONERROR);
        }
    }
}

void RemoveFrame() {
    if (!g_decoder.IsLoaded()) return;
    if (g_decoder.GetFrameCount() <= 1) {
        MessageBoxW(g_hwndMain, L"Cannot remove the last frame.", L"Warning", MB_OK | MB_ICONWARNING);
        return;
    }

    if (g_editor.RemoveFrame(g_selectedFrame)) {
        if (g_selectedFrame >= g_decoder.GetFrameCount()) {
            g_selectedFrame = g_decoder.GetFrameCount() - 1;
        }
        g_timeline.SelectFrame(g_selectedFrame);
        RefreshAll();
    }
}

void MoveFrameUp() {
    if (!g_decoder.IsLoaded() || g_selectedFrame == 0) return;

    if (g_editor.MoveFrame(g_selectedFrame, g_selectedFrame - 1)) {
        g_selectedFrame--;
        g_timeline.SelectFrame(g_selectedFrame);
        RefreshAll();
    }
}

void MoveFrameDown() {
    if (!g_decoder.IsLoaded() || g_selectedFrame >= g_decoder.GetFrameCount() - 1) return;

    if (g_editor.MoveFrame(g_selectedFrame, g_selectedFrame + 1)) {
        g_selectedFrame++;
        g_timeline.SelectFrame(g_selectedFrame);
        RefreshAll();
    }
}

void ReplaceFrame() {
    if (!g_decoder.IsLoaded()) return;

    wchar_t filePath[MAX_PATH] = {0};
    OPENFILENAMEW ofn = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_hwndMain;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Image Files (*.png;*.bmp;*.jpg;*.gif)\0*.png;*.bmp;*.jpg;*.gif\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn)) {
        if (g_editor.ReplaceFrameFromFile(g_selectedFrame, filePath)) {
            RefreshAll();
        } else {
            MessageBoxW(g_hwndMain, L"Failed to replace frame.", L"Error", MB_OK | MB_ICONERROR);
        }
    }
}

void UpdateDelay() {
    if (!g_decoder.IsLoaded()) return;

    wchar_t text[16];
    GetWindowTextW(g_hwndDelayEdit, text, 16);
    UINT delay = _wtoi(text);
    if (delay < 10) delay = 10;

    if (g_editor.SetFrameDelay(g_selectedFrame, delay)) {
        g_timeline.RefreshThumbnails();
        UpdateFrameInfo();
    }
}

void TogglePlay() {
    g_isPlaying = !g_isPlaying;

    if (g_isPlaying) {
        g_playIndex = g_selectedFrame;
        g_playTimer = SetTimer(g_hwndMain, 1, 100, nullptr);
    } else {
        KillTimer(g_hwndMain, 1);
        g_playTimer = 0;
    }
}

void OnPlayTimer() {
    if (!g_isPlaying) return;

    g_playIndex++;
    if (g_playIndex >= g_decoder.GetFrameCount()) {
        g_playIndex = 0;
    }

    g_selectedFrame = g_playIndex;
    g_timeline.SelectFrame(g_playIndex);
    UpdatePreview();

    Frame* frame = g_editor.GetFrame(g_playIndex);
    if (frame) {
        KillTimer(g_hwndMain, 1);
        g_playTimer = SetTimer(g_hwndMain, 1, frame->delay, nullptr);
    }
}

LRESULT CALLBACK PreviewWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT clientRect;
            GetClientRect(hwnd, &clientRect);

            Gdiplus::Graphics graphics(hdc);
            graphics.Clear(Gdiplus::Color(50, 50, 50));

            if (g_pPreviewBitmap) {
                UINT imgWidth = g_pPreviewBitmap->GetWidth();
                UINT imgHeight = g_pPreviewBitmap->GetHeight();

                float scaleX = (float)(clientRect.right - 20) / imgWidth;
                float scaleY = (float)(clientRect.bottom - 20) / imgHeight;
                float scale = min(scaleX, scaleY);

                int drawWidth = (int)(imgWidth * scale);
                int drawHeight = (int)(imgHeight * scale);
                int offsetX = (clientRect.right - drawWidth) / 2;
                int offsetY = (clientRect.bottom - drawHeight) / 2;

                graphics.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
                graphics.DrawImage(g_pPreviewBitmap, offsetX, offsetY, drawWidth, drawHeight);
            } else {
                Gdiplus::SolidBrush textBrush(Gdiplus::Color(150, 150, 150));
                Gdiplus::Font font(L"Segoe UI", 14);
                graphics.DrawString(L"Open a GIF to preview", -1, &font,
                    Gdiplus::PointF(20, (clientRect.bottom - 20) / 2), &textBrush);
            }

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void RegisterPreviewWindow() {
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = PreviewWndProc;
    wc.hInstance = g_hInstance;
    wc.lpszClassName = L"GifPreview";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassW(&wc);
}

void CreateChildWindows(HWND parentHwnd) {
    RECT clientRect;
    GetClientRect(parentHwnd, &clientRect);

    int previewY = 0;
    int previewHeight = PREVIEW_HEIGHT;
    int controlY = previewHeight;
    int timelineY = clientRect.bottom - TIMELINE_HEIGHT;

    RegisterPreviewWindow();

    g_hwndPreview = CreateWindowExW(0, L"GifPreview", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        0, previewY, clientRect.right, previewHeight,
        parentHwnd, nullptr, g_hInstance, nullptr);

    g_hwndToolbar = CreateWindowExW(0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_WHITERECT,
        0, controlY, clientRect.right, CONTROL_PANEL_HEIGHT,
        parentHwnd, nullptr, g_hInstance, nullptr);

    int btnY = controlY + 15;
    int labelY = controlY + 20;
    int editY = controlY + 18;

    CreateWindowExW(0, L"BUTTON", L"Open",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, btnY, 80, 30,
        parentHwnd, (HMENU)ID_BUTTON_OPEN, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Save",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        100, btnY, 80, 30,
        parentHwnd, (HMENU)ID_BUTTON_SAVE, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Export PNG",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        190, btnY, 100, 30,
        parentHwnd, (HMENU)ID_BUTTON_EXPORT_PNG, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Optimize",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        300, btnY, 100, 30,
        parentHwnd, (HMENU)ID_BUTTON_OPTIMIZE, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Play",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        410, btnY, 80, 30,
        parentHwnd, (HMENU)ID_BUTTON_PLAY, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Add",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        500, btnY, 60, 30,
        parentHwnd, (HMENU)ID_BUTTON_ADD, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Remove",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        570, btnY, 70, 30,
        parentHwnd, (HMENU)ID_BUTTON_REMOVE, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Move Up",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        650, btnY, 70, 30,
        parentHwnd, (HMENU)ID_BUTTON_MOVE_UP, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Move Down",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        730, btnY, 80, 30,
        parentHwnd, (HMENU)ID_BUTTON_MOVE_DOWN, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Replace",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        820, btnY, 80, 30,
        parentHwnd, (HMENU)ID_BUTTON_REPLACE, g_hInstance, nullptr);

    CreateWindowExW(0, L"STATIC", L"Delay(ms):",
        WS_CHILD | WS_VISIBLE | SS_RIGHT,
        910, labelY, 70, 20,
        parentHwnd, nullptr, g_hInstance, nullptr);

    g_hwndDelayEdit = CreateWindowExW(0, L"EDIT", L"100",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL,
        985, editY, 60, 24,
        parentHwnd, (HMENU)ID_EDIT_DELAY, g_hInstance, nullptr);

    CreateWindowExW(0, L"BUTTON", L"Apply",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        1050, btnY, 60, 30,
        parentHwnd, (HMENU)ID_BUTTON_DELAY_UP, g_hInstance, nullptr);

    CreateWindowExW(0, L"STATIC", L"Loops:",
        WS_CHILD | WS_VISIBLE | SS_RIGHT,
        1120, labelY, 50, 20,
        parentHwnd, nullptr, g_hInstance, nullptr);

    g_hwndLoopCountEdit = CreateWindowExW(0, L"EDIT", L"0",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL,
        1175, editY, 50, 24,
        parentHwnd, (HMENU)ID_EDIT_LOOPCOUNT, g_hInstance, nullptr);

    g_timeline.Create(parentHwnd, 0, timelineY, clientRect.right, TIMELINE_HEIGHT, ID_TIMELINE);

    g_hwndStatus = CreateWindowExW(0, L"STATIC", L"Ready",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, clientRect.bottom - 20, clientRect.right, 20,
        parentHwnd, nullptr, g_hInstance, nullptr);
}

void OnSelectionChanged(size_t index) {
    g_selectedFrame = index;
    UpdatePreview();
    UpdateFrameInfo();
}

void OnContextMenu(size_t index, POINT pt) {
    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, ID_MENU_ADD_FRAME, L"Add Frame");
    AppendMenuW(hMenu, MF_STRING, ID_MENU_REMOVE_FRAME, L"Remove Frame");
    AppendMenuW(hMenu, MF_STRING, ID_MENU_REPLACE_FRAME, L"Replace Frame");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_MENU_DUPLICATE_FRAME, L"Duplicate Frame");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_MENU_EXPORT_PNG, L"Export This Frame as PNG");

    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_hwndMain, nullptr);
    DestroyMenu(hMenu);
}

void OnDragDrop(size_t from, size_t to) {
    if (g_editor.MoveFrame(from, to)) {
        g_selectedFrame = to;
        g_timeline.SelectFrame(to);
        RefreshAll();
    }
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            CreateChildWindows(hwnd);
            g_timeline.SetSelectionCallback(OnSelectionChanged);
            g_timeline.SetContextMenuCallback(OnContextMenu);
            g_timeline.SetDragDropCallback(OnDragDrop);
            return 0;
        }

        case WM_SIZE: {
            RECT clientRect;
            GetClientRect(hwnd, &clientRect);

            MoveWindow(g_hwndPreview, 0, 0, clientRect.right, PREVIEW_HEIGHT, TRUE);
            MoveWindow(g_hwndToolbar, 0, PREVIEW_HEIGHT, clientRect.right, CONTROL_PANEL_HEIGHT, TRUE);
            MoveWindow(g_timeline.GetHwnd(), 0, clientRect.bottom - TIMELINE_HEIGHT,
                clientRect.right, TIMELINE_HEIGHT, TRUE);
            MoveWindow(g_hwndStatus, 0, clientRect.bottom - 20, clientRect.right, 20, TRUE);
            return 0;
        }

        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_BUTTON_OPEN:
                    OpenGifFile();
                    break;

                case ID_BUTTON_SAVE:
                    SaveGifFile();
                    break;

                case ID_BUTTON_EXPORT_PNG:
                    ExportPng();
                    break;

                case ID_BUTTON_OPTIMIZE:
                    OptimizeGif();
                    break;

                case ID_BUTTON_PLAY:
                    TogglePlay();
                    break;

                case ID_BUTTON_ADD:
                    AddFrame();
                    break;

                case ID_BUTTON_REMOVE:
                    RemoveFrame();
                    break;

                case ID_BUTTON_MOVE_UP:
                    MoveFrameUp();
                    break;

                case ID_BUTTON_MOVE_DOWN:
                    MoveFrameDown();
                    break;

                case ID_BUTTON_REPLACE:
                    ReplaceFrame();
                    break;

                case ID_BUTTON_DELAY_UP:
                    UpdateDelay();
                    break;

                case ID_MENU_ADD_FRAME:
                    AddFrame();
                    break;

                case ID_MENU_REMOVE_FRAME:
                    RemoveFrame();
                    break;

                case ID_MENU_REPLACE_FRAME:
                    ReplaceFrame();
                    break;

                case ID_MENU_DUPLICATE_FRAME: {
                    Frame* frame = g_editor.GetFrame(g_selectedFrame);
                    if (frame && frame->bitmap) {
                        Frame newFrame;
                        Gdiplus::Bitmap* cloned = frame->bitmap->Clone(
                            Gdiplus::Rect(0, 0, frame->bitmap->GetWidth(), frame->bitmap->GetHeight()),
                            PixelFormat32bppARGB);
                        newFrame.bitmap.reset(cloned);
                        newFrame.delay = frame->delay;
                        newFrame.width = frame->width;
                        newFrame.height = frame->height;
                        g_editor.AddFrame(g_selectedFrame + 1, std::move(newFrame));
                        RefreshAll();
                    }
                    break;
                }

                case ID_MENU_EXPORT_PNG: {
                    wchar_t filePath[MAX_PATH] = {0};
                    OPENFILENAMEW ofn = {0};
                    ofn.lStructSize = sizeof(ofn);
                    ofn.hwndOwner = g_hwndMain;
                    ofn.lpstrFile = filePath;
                    ofn.nMaxFile = MAX_PATH;
                    ofn.lpstrFilter = L"PNG Files (*.png)\0*.png\0";
                    ofn.nFilterIndex = 1;
                    ofn.Flags = OFN_OVERWRITEPROMPT;
                    ofn.lpstrDefExt = L"png";

                    if (GetSaveFileNameW(&ofn)) {
                        Frame* frame = g_editor.GetFrame(g_selectedFrame);
                        if (frame) {
                            g_exporter.ExportFrame(filePath, *frame);
                        }
                    }
                    break;
                }
            }
            return 0;
        }

        case WM_TIMER: {
            if (wParam == 1) {
                OnPlayTimer();
            }
            return 0;
        }

        case WM_DESTROY:
            if (g_playTimer) {
                KillTimer(hwnd, 1);
            }
            if (g_pPreviewBitmap) {
                delete g_pPreviewBitmap;
            }
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                    PWSTR lpCmdLine, int nCmdShow) {
    g_hInstance = hInstance;

    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    INITCOMMONCONTROLSEX icc = {0};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"GifEditorMain";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClassW(&wc);

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    int windowWidth = min(1300, screenWidth - 100);
    int windowHeight = min(550, screenHeight - 100);

    g_hwndMain = CreateWindowExW(0, L"GifEditorMain", L"GIF Editor - Frame Animation Tool",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        (screenWidth - windowWidth) / 2, (screenHeight - windowHeight) / 2,
        windowWidth, windowHeight,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(g_hwndMain, nCmdShow);
    UpdateWindow(g_hwndMain);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    CoUninitialize();
    Gdiplus::GdiplusShutdown(gdiplusToken);

    return (int)msg.wParam;
}
