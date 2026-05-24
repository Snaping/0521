#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <map>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

#define ID_SPY_STATIC     1001
#define ID_SPY_PIC        1002
#define ID_TREE_WINDOW    1003
#define ID_EDIT_CLASS     1004
#define ID_EDIT_TITLE     1005
#define ID_EDIT_HANDLE    1006
#define ID_EDIT_STYLE     1007
#define ID_EDIT_EXSTYLE   1008
#define ID_EDIT_RECT      1009
#define ID_EDIT_PROCESS   1010
#define ID_EDIT_THREAD    1011
#define ID_EDIT_MSG       1012
#define ID_BTN_SENDMSG    1013
#define ID_BTN_REFRESH    1014
#define ID_BTN_REDRAW     1015
#define ID_BTN_TOP        1016
#define ID_BTN_HIDE       1017
#define ID_BTN_SHOW       1018
#define ID_BTN_CLOSE      1019
#define ID_BTN_SETTEXT    1020
#define ID_LIST_STYLE     1021
#define ID_LIST_EXSTYLE   1022
#define ID_EDIT_SETTEXT   1023

#define IDC_STATIC_CLASS  2001
#define IDC_STATIC_TITLE  2002
#define IDC_STATIC_HANDLE 2003
#define IDC_STATIC_STYLE  2004
#define IDC_STATIC_EXSTYLE 2005
#define IDC_STATIC_RECT   2006
#define IDC_STATIC_PROCESS 2007
#define IDC_STATIC_THREAD 2008

HWND g_hMainWnd = NULL;
HWND g_hwndTarget = NULL;
HWND g_hwndHighlight = NULL;
BOOL g_bDragging = FALSE;
HCURSOR g_hCrossCursor = NULL;
HINSTANCE g_hInstance = NULL;

struct StyleMap {
    DWORD value;
    const wchar_t* name;
};

StyleMap g_WindowStyles[] = {
    { WS_OVERLAPPED,      L"WS_OVERLAPPED" },
    { WS_POPUP,           L"WS_POPUP" },
    { WS_CHILD,           L"WS_CHILD" },
    { WS_MINIMIZE,        L"WS_MINIMIZE" },
    { WS_VISIBLE,         L"WS_VISIBLE" },
    { WS_DISABLED,        L"WS_DISABLED" },
    { WS_CLIPSIBLINGS,    L"WS_CLIPSIBLINGS" },
    { WS_CLIPCHILDREN,    L"WS_CLIPCHILDREN" },
    { WS_MAXIMIZE,        L"WS_MAXIMIZE" },
    { WS_CAPTION,         L"WS_CAPTION" },
    { WS_BORDER,          L"WS_BORDER" },
    { WS_DLGFRAME,        L"WS_DLGFRAME" },
    { WS_VSCROLL,         L"WS_VSCROLL" },
    { WS_HSCROLL,         L"WS_HSCROLL" },
    { WS_SYSMENU,         L"WS_SYSMENU" },
    { WS_THICKFRAME,      L"WS_THICKFRAME" },
    { WS_GROUP,           L"WS_GROUP" },
    { WS_TABSTOP,         L"WS_TABSTOP" },
    { WS_MINIMIZEBOX,     L"WS_MINIMIZEBOX" },
    { WS_MAXIMIZEBOX,     L"WS_MAXIMIZEBOX" },
    { 0, NULL }
};

StyleMap g_ExWindowStyles[] = {
    { WS_EX_DLGMODALFRAME,    L"WS_EX_DLGMODALFRAME" },
    { WS_EX_NOPARENTNOTIFY,   L"WS_EX_NOPARENTNOTIFY" },
    { WS_EX_TOPMOST,          L"WS_EX_TOPMOST" },
    { WS_EX_ACCEPTFILES,      L"WS_EX_ACCEPTFILES" },
    { WS_EX_TRANSPARENT,      L"WS_EX_TRANSPARENT" },
    { WS_EX_MDICHILD,         L"WS_EX_MDICHILD" },
    { WS_EX_TOOLWINDOW,       L"WS_EX_TOOLWINDOW" },
    { WS_EX_WINDOWEDGE,       L"WS_EX_WINDOWEDGE" },
    { WS_EX_CLIENTEDGE,       L"WS_EX_CLIENTEDGE" },
    { WS_EX_CONTEXTHELP,      L"WS_EX_CONTEXTHELP" },
    { WS_EX_RIGHT,            L"WS_EX_RIGHT" },
    { WS_EX_LEFT,             L"WS_EX_LEFT" },
    { WS_EX_RTLREADING,       L"WS_EX_RTLREADING" },
    { WS_EX_LTRREADING,       L"WS_EX_LTRREADING" },
    { WS_EX_LEFTSCROLLBAR,    L"WS_EX_LEFTSCROLLBAR" },
    { WS_EX_RIGHTSCROLLBAR,   L"WS_EX_RIGHTSCROLLBAR" },
    { WS_EX_CONTROLPARENT,    L"WS_EX_CONTROLPARENT" },
    { WS_EX_STATICEDGE,       L"WS_EX_STATICEDGE" },
    { WS_EX_APPWINDOW,        L"WS_EX_APPWINDOW" },
    { WS_EX_LAYERED,          L"WS_EX_LAYERED" },
    { WS_EX_NOINHERITLAYOUT,  L"WS_EX_NOINHERITLAYOUT" },
    { WS_EX_LAYOUTRTL,        L"WS_EX_LAYOUTRTL" },
    { WS_EX_COMPOSITED,       L"WS_EX_COMPOSITED" },
    { WS_EX_NOACTIVATE,       L"WS_EX_NOACTIVATE" },
    { 0, NULL }
};

void CreateHighlightWindow();
void DestroyHighlightWindow();
void UpdateHighlight(HWND hwnd);
void UpdateWindowInfo(HWND hwnd);
std::wstring GetProcessName(DWORD pid);
void ParseStyles(DWORD style, StyleMap* map, HWND hList);

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    static HWND hSpyPic = NULL;
    static HWND hEditClass, hEditTitle, hEditHandle, hEditStyle, hEditExStyle;
    static HWND hEditRect, hEditProcess, hEditThread, hEditMsg, hEditSetText;
    static HWND hListStyle, hListExStyle;
    static HBITMAP hBitmapCross = NULL;

    switch (message)
    {
    case WM_CREATE:
    {
        g_hMainWnd = hWnd;
        HDC hdc = GetDC(hWnd);
        
        CreateWindowW(L"STATIC", L"Drag spy to target window:", WS_CHILD | WS_VISIBLE,
            10, 10, 180, 20, hWnd, (HMENU)ID_SPY_STATIC, g_hInstance, NULL);

        hSpyPic = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_BITMAP | SS_NOTIFY,
            10, 35, 32, 32, hWnd, (HMENU)ID_SPY_PIC, g_hInstance, NULL);

        HDC hdcMem = CreateCompatibleDC(hdc);
        hBitmapCross = CreateCompatibleBitmap(hdc, 32, 32);
        HBITMAP hOldBmp = (HBITMAP)SelectObject(hdcMem, hBitmapCross);
        PatBlt(hdcMem, 0, 0, 32, 32, WHITENESS);
        
        HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
        HPEN hOldPen = (HPEN)SelectObject(hdcMem, hPen);
        MoveToEx(hdcMem, 0, 16, NULL);
        LineTo(hdcMem, 32, 16);
        MoveToEx(hdcMem, 16, 0, NULL);
        LineTo(hdcMem, 16, 32);
        
        Rectangle(hdcMem, 8, 8, 24, 24);
        SetPixel(hdcMem, 16, 16, RGB(255, 0, 0));
        
        SelectObject(hdcMem, hOldPen);
        DeleteObject(hPen);
        SelectObject(hdcMem, hOldBmp);
        DeleteDC(hdcMem);
        
        SendMessageW(hSpyPic, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hBitmapCross);

        int yPos = 80;
        int labelWidth = 70;
        int editWidth = 250;
        int editHeight = 22;

        #define CREATE_LABEL(id, text, x, y) \
            CreateWindowW(L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_RIGHT, \
                x, y, labelWidth, 18, hWnd, (HMENU)id, g_hInstance, NULL)

        #define CREATE_EDIT(id, x, y, readonly) \
            CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | (readonly ? ES_READONLY : 0), \
                x + labelWidth + 10, y, editWidth, editHeight, hWnd, (HMENU)id, g_hInstance, NULL)

        CREATE_LABEL(IDC_STATIC_HANDLE, L"Handle:", 10, yPos);
        hEditHandle = CREATE_EDIT(ID_EDIT_HANDLE, 10, yPos, TRUE);
        yPos += 28;

        CREATE_LABEL(IDC_STATIC_CLASS, L"Class:", 10, yPos);
        hEditClass = CREATE_EDIT(ID_EDIT_CLASS, 10, yPos, TRUE);
        yPos += 28;

        CREATE_LABEL(IDC_STATIC_TITLE, L"Title:", 10, yPos);
        hEditTitle = CREATE_EDIT(ID_EDIT_TITLE, 10, yPos, TRUE);
        yPos += 28;

        CREATE_LABEL(IDC_STATIC_RECT, L"Rect:", 10, yPos);
        hEditRect = CREATE_EDIT(ID_EDIT_RECT, 10, yPos, TRUE);
        yPos += 28;

        CREATE_LABEL(IDC_STATIC_PROCESS, L"Process:", 10, yPos);
        hEditProcess = CREATE_EDIT(ID_EDIT_PROCESS, 10, yPos, TRUE);
        yPos += 28;

        CREATE_LABEL(IDC_STATIC_THREAD, L"Thread:", 10, yPos);
        hEditThread = CREATE_EDIT(ID_EDIT_THREAD, 10, yPos, TRUE);
        yPos += 28;

        CreateWindowW(L"STATIC", L"Window Styles:", WS_CHILD | WS_VISIBLE,
            10, yPos, 100, 18, hWnd, NULL, g_hInstance, NULL);
        yPos += 20;

        CREATE_LABEL(IDC_STATIC_STYLE, L"Value:", 10, yPos);
        hEditStyle = CREATE_EDIT(ID_EDIT_STYLE, 10, yPos, TRUE);
        yPos += 28;

        hListStyle = CreateWindowW(L"LISTBOX", L"", 
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
            90, yPos, editWidth, 80, hWnd, (HMENU)ID_LIST_STYLE, g_hInstance, NULL);
        yPos += 90;

        CreateWindowW(L"STATIC", L"Extended Styles:", WS_CHILD | WS_VISIBLE,
            10, yPos, 100, 18, hWnd, NULL, g_hInstance, NULL);
        yPos += 20;

        CREATE_LABEL(IDC_STATIC_EXSTYLE, L"Value:", 10, yPos);
        hEditExStyle = CREATE_EDIT(ID_EDIT_EXSTYLE, 10, yPos, TRUE);
        yPos += 28;

        hListExStyle = CreateWindowW(L"LISTBOX", L"", 
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
            90, yPos, editWidth, 80, hWnd, (HMENU)ID_LIST_EXSTYLE, g_hInstance, NULL);
        yPos += 100;

        int btnY = 80;
        int btnX = 370;
        int btnWidth = 100;
        int btnHeight = 30;

        #define CREATE_BTN(id, text, x, y) \
            CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, \
                x, y, btnWidth, btnHeight, hWnd, (HMENU)id, g_hInstance, NULL)

        CREATE_BTN(ID_BTN_REFRESH, L"Refresh", btnX, btnY);
        btnY += 38;
        CREATE_BTN(ID_BTN_REDRAW, L"Redraw", btnX, btnY);
        btnY += 38;
        CREATE_BTN(ID_BTN_TOP, L"Topmost", btnX, btnY);
        btnY += 38;
        CREATE_BTN(ID_BTN_SHOW, L"Show", btnX, btnY);
        btnY += 38;
        CREATE_BTN(ID_BTN_HIDE, L"Hide", btnX, btnY);
        btnY += 38;
        CREATE_BTN(ID_BTN_CLOSE, L"Close", btnX, btnY);
        btnY += 50;

        CreateWindowW(L"STATIC", L"Send Msg:", WS_CHILD | WS_VISIBLE,
            btnX, btnY, 80, 20, hWnd, NULL, g_hInstance, NULL);
        btnY += 25;
        hEditMsg = CreateWindowW(L"EDIT", L"WM_CLOSE", 
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            btnX, btnY, btnWidth, 25, hWnd, (HMENU)ID_EDIT_MSG, g_hInstance, NULL);
        btnY += 32;
        CREATE_BTN(ID_BTN_SENDMSG, L"Send Msg", btnX, btnY);
        btnY += 45;

        CreateWindowW(L"STATIC", L"Set Text:", WS_CHILD | WS_VISIBLE,
            btnX, btnY, 80, 20, hWnd, NULL, g_hInstance, NULL);
        btnY += 25;
        hEditSetText = CreateWindowW(L"EDIT", L"", 
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            btnX, btnY, btnWidth, 25, hWnd, (HMENU)ID_EDIT_SETTEXT, g_hInstance, NULL);
        btnY += 32;
        CREATE_BTN(ID_BTN_SETTEXT, L"Set Text", btnX, btnY);

        g_hCrossCursor = LoadCursor(NULL, IDC_CROSS);
        CreateHighlightWindow();
        ReleaseDC(hWnd, hdc);
        break;
    }

    case WM_COMMAND:
    {
        WORD wmId = LOWORD(wParam);
        WORD wmEvent = HIWORD(wParam);

        if (wmId == ID_BTN_REFRESH)
        {
            if (g_hwndTarget)
                UpdateWindowInfo(g_hwndTarget);
        }
        else if (wmId == ID_BTN_REDRAW)
        {
            if (g_hwndTarget)
            {
                InvalidateRect(g_hwndTarget, NULL, TRUE);
                UpdateWindow(g_hwndTarget);
            }
        }
        else if (wmId == ID_BTN_TOP)
        {
            if (g_hwndTarget)
            {
                LONG exStyle = GetWindowLongW(g_hwndTarget, GWL_EXSTYLE);
                if (exStyle & WS_EX_TOPMOST)
                {
                    SetWindowPos(g_hwndTarget, HWND_NOTOPMOST, 0, 0, 0, 0,
                        SWP_NOMOVE | SWP_NOSIZE);
                }
                else
                {
                    SetWindowPos(g_hwndTarget, HWND_TOPMOST, 0, 0, 0, 0,
                        SWP_NOMOVE | SWP_NOSIZE);
                }
            }
        }
        else if (wmId == ID_BTN_SHOW)
        {
            if (g_hwndTarget)
                ShowWindow(g_hwndTarget, SW_SHOW);
        }
        else if (wmId == ID_BTN_HIDE)
        {
            if (g_hwndTarget)
                ShowWindow(g_hwndTarget, SW_HIDE);
        }
        else if (wmId == ID_BTN_CLOSE)
        {
            if (g_hwndTarget)
                SendMessageW(g_hwndTarget, WM_CLOSE, 0, 0);
        }
        else if (wmId == ID_BTN_SENDMSG)
        {
            if (g_hwndTarget)
            {
                wchar_t msgName[256];
                GetWindowTextW(GetDlgItem(hWnd, ID_EDIT_MSG), msgName, 256);
                
                UINT msg = 0;
                if (wcscmp(msgName, L"WM_CLOSE") == 0) msg = WM_CLOSE;
                else if (wcscmp(msgName, L"WM_QUIT") == 0) msg = WM_QUIT;
                else if (wcscmp(msgName, L"WM_PAINT") == 0) msg = WM_PAINT;
                else if (wcscmp(msgName, L"WM_ACTIVATE") == 0) msg = WM_ACTIVATE;
                else if (wcsncmp(msgName, L"0x", 2) == 0 || wcsncmp(msgName, L"0X", 2) == 0)
                    msg = wcstoul(msgName, NULL, 16);
                else
                    msg = wcstoul(msgName, NULL, 10);

                if (msg != 0)
                    SendMessageW(g_hwndTarget, msg, 0, 0);
            }
        }
        else if (wmId == ID_BTN_SETTEXT)
        {
            if (g_hwndTarget)
            {
                wchar_t text[1024];
                GetWindowTextW(GetDlgItem(hWnd, ID_EDIT_SETTEXT), text, 1024);
                SetWindowTextW(g_hwndTarget, text);
                UpdateWindowInfo(g_hwndTarget);
            }
        }
        break;
    }

    case WM_SETCURSOR:
    {
        if (g_bDragging)
        {
            SetCursor(g_hCrossCursor);
            return TRUE;
        }
        break;
    }

    case WM_LBUTTONDOWN:
    {
        POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        HWND hSpy = GetDlgItem(hWnd, ID_SPY_PIC);
        RECT rcSpy;
        GetWindowRect(hSpy, &rcSpy);
        ScreenToClient(hWnd, (LPPOINT)&rcSpy);
        ScreenToClient(hWnd, ((LPPOINT)&rcSpy) + 1);

        if (PtInRect(&rcSpy, pt))
        {
            g_bDragging = TRUE;
            SetCapture(hWnd);
            SetCursor(g_hCrossCursor);
        }
        break;
    }

    case WM_MOUSEMOVE:
    {
        if (g_bDragging)
        {
            POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ClientToScreen(hWnd, &pt);
            
            HWND hwndUnder = WindowFromPoint(pt);
            if (hwndUnder && hwndUnder != hWnd && hwndUnder != g_hwndHighlight)
            {
                hwndUnder = GetAncestor(hwndUnder, GA_ROOT);
                if (hwndUnder && hwndUnder != g_hwndTarget)
                {
                    g_hwndTarget = hwndUnder;
                    UpdateHighlight(hwndUnder);
                    UpdateWindowInfo(hwndUnder);
                }
            }
            SetCursor(g_hCrossCursor);
        }
        break;
    }

    case WM_LBUTTONUP:
    {
        if (g_bDragging)
        {
            g_bDragging = FALSE;
            ReleaseCapture();
            DestroyHighlightWindow();
        }
        break;
    }

    case WM_SIZE:
    {
        InvalidateRect(hWnd, NULL, TRUE);
        break;
    }

    case WM_DESTROY:
    {
        DestroyHighlightWindow();
        PostQuitMessage(0);
        break;
    }

    default:
        return DefWindowProcW(hWnd, message, wParam, lParam);
    }
    return 0;
}

void CreateHighlightWindow()
{
    if (g_hwndHighlight)
        return;

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = g_hInstance;
    wc.lpszClassName = L"WinSpyHighlight";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    RegisterClassExW(&wc);

    g_hwndHighlight = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        L"WinSpyHighlight", L"",
        WS_POPUP | WS_VISIBLE,
        0, 0, 0, 0,
        NULL, NULL, g_hInstance, NULL);
}

void DestroyHighlightWindow()
{
    if (g_hwndHighlight)
    {
        DestroyWindow(g_hwndHighlight);
        g_hwndHighlight = NULL;
    }
}

void UpdateHighlight(HWND hwnd)
{
    if (!g_hwndHighlight || !hwnd)
        return;

    RECT rc;
    GetWindowRect(hwnd, &rc);
    
    int borderWidth = 3;
    
    SetWindowPos(g_hwndHighlight, HWND_TOPMOST,
        rc.left - borderWidth, rc.top - borderWidth,
        rc.right - rc.left + borderWidth * 2,
        rc.bottom - rc.top + borderWidth * 2,
        SWP_SHOWWINDOW | SWP_NOACTIVATE);

    HDC hdc = GetWindowDC(g_hwndHighlight);
    HDC hdcMem = CreateCompatibleDC(hdc);
    int w = rc.right - rc.left + borderWidth * 2;
    int h = rc.bottom - rc.top + borderWidth * 2;
    HBITMAP hBmp = CreateCompatibleBitmap(hdc, w, h);
    HBITMAP hOldBmp = (HBITMAP)SelectObject(hdcMem, hBmp);

    PatBlt(hdcMem, 0, 0, w, h, WHITENESS);
    
    HPEN hPen = CreatePen(PS_SOLID, borderWidth, RGB(255, 0, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdcMem, hPen);
    SelectObject(hdcMem, GetStockObject(NULL_BRUSH));
    Rectangle(hdcMem, 0, 0, w, h);

    BitBlt(hdc, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);

    SelectObject(hdcMem, hOldPen);
    DeleteObject(hPen);
    SelectObject(hdcMem, hOldBmp);
    DeleteObject(hBmp);
    DeleteDC(hdcMem);
    ReleaseDC(g_hwndHighlight, hdc);
}

std::wstring GetProcessName(DWORD pid)
{
    std::wstring result = L"Unknown";
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot != INVALID_HANDLE_VALUE)
    {
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(PROCESSENTRY32W);
        if (Process32FirstW(hSnapshot, &pe))
        {
            do
            {
                if (pe.th32ProcessID == pid)
                {
                    result = pe.szExeFile;
                    break;
                }
            } while (Process32NextW(hSnapshot, &pe));
        }
        CloseHandle(hSnapshot);
    }
    return result;
}

void ParseStyles(DWORD style, StyleMap* map, HWND hList)
{
    SendMessageW(hList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; map[i].name; i++)
    {
        if (style & map[i].value)
        {
            SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)map[i].name);
        }
    }
}

void UpdateWindowInfo(HWND hwnd)
{
    if (!hwnd || !g_hMainWnd)
        return;

    wchar_t buf[1024];
    
    swprintf_s(buf, L"0x%08IX", (DWORD_PTR)hwnd);
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_HANDLE), buf);

    GetClassNameW(hwnd, buf, 1024);
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_CLASS), buf);

    GetWindowTextW(hwnd, buf, 1024);
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_TITLE), buf);

    RECT rc;
    GetWindowRect(hwnd, &rc);
    swprintf_s(buf, L"(%d, %d) - (%d, %d)  %dx%d",
        rc.left, rc.top, rc.right, rc.bottom,
        rc.right - rc.left, rc.bottom - rc.top);
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_RECT), buf);

    DWORD pid = 0;
    DWORD tid = GetWindowThreadProcessId(hwnd, &pid);
    swprintf_s(buf, L"%d (%s)", pid, GetProcessName(pid).c_str());
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_PROCESS), buf);
    swprintf_s(buf, L"%d", tid);
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_THREAD), buf);

    DWORD style = GetWindowLongW(hwnd, GWL_STYLE);
    DWORD exStyle = GetWindowLongW(hwnd, GWL_EXSTYLE);
    
    swprintf_s(buf, L"0x%08X", style);
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_STYLE), buf);
    swprintf_s(buf, L"0x%08X", exStyle);
    SetWindowTextW(GetDlgItem(g_hMainWnd, ID_EDIT_EXSTYLE), buf);

    ParseStyles(style, g_WindowStyles, GetDlgItem(g_hMainWnd, ID_LIST_STYLE));
    ParseStyles(exStyle, g_ExWindowStyles, GetDlgItem(g_hMainWnd, ID_LIST_EXSTYLE));
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    g_hInstance = hInstance;

    WNDCLASSEXW wcex;
    wcex.cbSize = sizeof(WNDCLASSEXW);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = L"WinSpyTool";
    wcex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    RegisterClassExW(&wcex);

    HWND hWnd = CreateWindowW(L"WinSpyTool", L"WinSpy Tool",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, 0, 520, 600,
        NULL, NULL, hInstance, NULL);

    if (!hWnd)
    {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
