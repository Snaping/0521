#include "pmi/app.h"

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <string>
#include <sstream>
#include <iomanip>
#include <time.h>

namespace pmi {

static const wchar_t kClassName[]  = L"PMI_MainWindow";
static const int kListId           = 100;
static const int kBtnInjectId      = 101;
static const int kBtnUninjectId    = 102;
static const int kBtnSendId        = 103;
static const int kBtnCopyId        = 104;
static const int kBtnUnloadId      = 105;
static const int kBtnRefreshId     = 106;
static const int kEditMsgId        = 200;
static const int kEditWpId         = 201;
static const int kEditLpId         = 202;
static const int kEditDataId       = 203;
static const int kLogId            = 300;
static const int kStatusId         = 301;
static const int kBtnApiHookId     = 302;
static const int kBtnRemoveHookId  = 303;
static const int kBtnRefreshAcksId = 304;
static const int kApiHookListId    = 305;
static const int kAckListId        = 306;
static const int kEditModuleId     = 307;
static const int kEditProcId       = 308;
static const int kComboRedirectId  = 309;
static const int kEditReturnId     = 310;
static const int kTimerRefreshId   = 400;

static const int kLblMsgId         = 500;
static const int kLblWpId          = 501;
static const int kLblLpId          = 502;
static const int kLblDataId        = 503;
static const int kLblModuleId      = 504;
static const int kLblProcId        = 505;
static const int kLblRedirectId    = 506;
static const int kLblReturnId      = 507;
static const int kLblHookListId    = 508;
static const int kLblAckListId     = 509;
static const int kLblProcessId     = 510;
static const int kLblMsgSectionId  = 511;
static const int kLblHookSectionId = 512;

static const int kColPid           = 0;
static const int kColTitle         = 1;
static const int kColClass         = 2;
static const int kColProc          = 3;
static const int kColStatus        = 4;

static const int kHookColSlot      = 0;
static const int kHookColModule    = 1;
static const int kHookColProc      = 2;
static const int kHookColCalls     = 3;
static const int kHookColStatus    = 4;

static const int kAckColMsgId      = 0;
static const int kAckColPid        = 1;
static const int kAckColMsg        = 2;
static const int kAckColResult     = 3;
static const int kAckColTime       = 4;

static const wchar_t* kRedirectNames[] = {
    L"None", L"Return 0", L"Return 1", L"Custom", L"Modify Args", L"Log Only"
};

MainWindow::MainWindow() = default;
MainWindow::~MainWindow() = default;

static MainWindow* g_self = nullptr;

bool ShowMsgEditorDialog(HWND parent, uint32_t& outMsg, WPARAM& outWp,
                         LPARAM& outLp, std::wstring& outData);

int MainWindow::Run(HINSTANCE hInst, int nCmdShow) {
    hInst_ = hInst;

    shm_ = std::make_unique<SharedMemoryManager>();
    injector_ = std::make_unique<Injector>(*shm_);
    monitor_ = std::make_unique<Monitor>(*shm_);

    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);

    hwnd_ = CreateWindowExW(
        0, kClassName, L"Process Message Injector - API Hook Edition",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1400, 900,
        nullptr, nullptr, hInst, this);

    if (!hwnd_) return -1;

    ShowWindow(hwnd_, nCmdShow);
    UpdateWindow(hwnd_);

    RefreshProcessList();

    monitor_->Start(
        [this](const LogEntry& e) { AppendLog(e); },
        [this](const MessageAck& ack) { AppendAck(ack); }
    );

    SetTimer(hwnd_, kTimerRefreshId, 1000, nullptr);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    KillTimer(hwnd_, kTimerRefreshId);
    monitor_->Stop();
    return (int)msg.wParam;
}

LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* self = (MainWindow*)((CREATESTRUCTW*)lp)->lpCreateParams;
        self->hwnd_ = hwnd;
        g_self = self;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    }

    auto* self = (MainWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!self) return DefWindowProcW(hwnd, msg, wp, lp);

    self->hwnd_ = hwnd;
    g_self = self;

    switch (msg) {
        case WM_CREATE:
            self->CreateChildren(hwnd);
            if (!self->shm_->Open(hwnd)) {
                MessageBoxW(hwnd, L"Failed to open shared memory", L"Error", MB_ICONERROR);
            }
            return 0;

        case WM_TIMER:
            if (wp == kTimerRefreshId) {
                self->OnRefreshAcks();
            }
            return 0;

        case WM_SIZE: {
            int w = LOWORD(lp);
            int h = HIWORD(lp);

            MoveWindow(self->hLblProcess_, 10, 5, 200, 20, TRUE);
            MoveWindow(self->hList_, 10, 25, w - 20, 180, TRUE);

            int section1Y = 215;
            MoveWindow(self->hLblMsgSection_, 10, section1Y, 300, 20, TRUE);

            int lblY = section1Y + 25;
            int editY = section1Y + 45;
            MoveWindow(self->hLblMsg_, 10, lblY, 80, 20, TRUE);
            MoveWindow(self->hEditMsg_, 10, editY, 80, 24, TRUE);
            MoveWindow(self->hLblWp_, 100, lblY, 80, 20, TRUE);
            MoveWindow(self->hEditWp_, 100, editY, 100, 24, TRUE);
            MoveWindow(self->hLblLp_, 210, lblY, 80, 20, TRUE);
            MoveWindow(self->hEditLp_, 210, editY, 100, 24, TRUE);
            MoveWindow(self->hLblDataId_, 320, lblY, 200, 20, TRUE);
            MoveWindow(self->hEditData_, 320, editY, w - 330, 24, TRUE);

            int btnY = editY + 35;
            MoveWindow(self->hBtnInject_, 10, btnY, 100, 28, TRUE);
            MoveWindow(self->hBtnUninject_, 120, btnY, 100, 28, TRUE);
            MoveWindow(self->hBtnSend_, 230, btnY, 140, 28, TRUE);
            MoveWindow(self->hBtnCopy_, 380, btnY, 140, 28, TRUE);
            MoveWindow(self->hBtnUnload_, 530, btnY, 140, 28, TRUE);

            int section2Y = btnY + 45;
            MoveWindow(self->hLblHookSection_, 10, section2Y, 300, 20, TRUE);

            int hookLblY = section2Y + 25;
            int hookEditY = section2Y + 45;
            MoveWindow(self->hLblModuleId_, 10, hookLblY, 150, 20, TRUE);
            MoveWindow(self->hEditModule_, 10, hookEditY, 150, 24, TRUE);
            MoveWindow(self->hLblProcId_, 170, hookLblY, 200, 20, TRUE);
            MoveWindow(self->hEditProc_, 170, hookEditY, 200, 24, TRUE);
            MoveWindow(self->hLblRedirectId_, 380, hookLblY, 120, 20, TRUE);
            MoveWindow(self->hComboRedirect_, 380, hookEditY, 120, 200, TRUE);
            MoveWindow(self->hLblReturnId_, 510, hookLblY, 100, 20, TRUE);
            MoveWindow(self->hEditReturn_, 510, hookEditY, 100, 24, TRUE);
            MoveWindow(self->hBtnApiHook_, 620, hookEditY, 120, 28, TRUE);
            MoveWindow(self->hBtnRemoveHook_, 750, hookEditY, 120, 28, TRUE);

            int listY = hookEditY + 45;
            int listH = 160;
            MoveWindow(self->hLblHookListId_, 10, listY - 20, 300, 20, TRUE);
            MoveWindow(self->hLblAckListId_, (w - 30) / 2 + 20, listY - 20, 300, 20, TRUE);
            MoveWindow(self->hApiHookList_, 10, listY, (w - 30) / 2, listH, TRUE);
            MoveWindow(self->hAckList_, (w - 30) / 2 + 20, listY, (w - 30) / 2, listH, TRUE);

            int logY = listY + listH + 10;
            MoveWindow(self->hLog_, 10, logY, w - 20, h - logY - 60, TRUE);
            MoveWindow(self->hStatus_, 10, h - 32, w - 20, 24, TRUE);
            return 0;
        }

        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case kBtnRefreshId:
                    self->RefreshProcessList();
                    break;
                case kBtnInjectId:
                    self->OnInject();
                    break;
                case kBtnUninjectId:
                    self->OnUninject();
                    break;
                case kBtnSendId:
                    self->OnSendMessage();
                    break;
                case kBtnCopyId:
                    self->OnCopyData();
                    break;
                case kBtnUnloadId:
                    self->OnRequestUnload();
                    break;
                case kBtnApiHookId:
                    self->OnInstallApiHook();
                    break;
                case kBtnRemoveHookId:
                    self->OnRemoveApiHook();
                    break;
                case kBtnRefreshAcksId:
                    self->OnRefreshAcks();
                    break;
            }
            return 0;
        }

        case WM_COPYDATA: {
            COPYDATASTRUCT* cds = (COPYDATASTRUCT*)lp;
            std::wostringstream oss;
            oss << L"WM_COPYDATA received: dwData=" << cds->dwData
                << L" cbData=" << cds->cbData;
            self->AppendLog(LogEntry{(uint64_t)GetTickCount64(),
                GetCurrentProcessId(), GetCurrentThreadId(),
                LogKind::Info, (uint32_t)WM_COPYDATA,
                (uintptr_t)(ULONG_PTR)cds->dwData, (uintptr_t)(ULONG_PTR)cds->cbData, 0, 0, L""});
            return 0;
        }

        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

bool MainWindow::CreateChildren(HWND hParent) {
    HFONT hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HFONT hBoldFont = CreateFontW(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HFONT hSectionFont = CreateFontW(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    hLblProcess_ = CreateWindowExW(0, WC_STATICW, L"[1] Target Processes (select one):",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblProcessId, hInst_, nullptr);
    SendMessageW(hLblProcess_, WM_SETFONT, (WPARAM)hSectionFont, TRUE);

    hList_ = CreateWindowExW(
        0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 0, 0, hParent, (HMENU)kListId, hInst_, nullptr);

    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    col.cx = 80;  col.pszText = (LPWSTR)L"PID";      col.iSubItem = kColPid;
    ListView_InsertColumn(hList_, kColPid, &col);
    col.cx = 300; col.pszText = (LPWSTR)L"Title";    col.iSubItem = kColTitle;
    ListView_InsertColumn(hList_, kColTitle, &col);
    col.cx = 150; col.pszText = (LPWSTR)L"Class";    col.iSubItem = kColClass;
    ListView_InsertColumn(hList_, kColClass, &col);
    col.cx = 150; col.pszText = (LPWSTR)L"Process";  col.iSubItem = kColProc;
    ListView_InsertColumn(hList_, kColProc, &col);
    col.cx = 100; col.pszText = (LPWSTR)L"Status";   col.iSubItem = kColStatus;
    ListView_InsertColumn(hList_, kColStatus, &col);
    SendMessageW(hList_, WM_SETFONT, (WPARAM)hFont, TRUE);

    hLblMsgSection_ = CreateWindowExW(0, WC_STATICW, L"[2] Message Injection:",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblMsgSectionId, hInst_, nullptr);
    SendMessageW(hLblMsgSection_, WM_SETFONT, (WPARAM)hSectionFont, TRUE);

    hLblMsg_ = CreateWindowExW(0, WC_STATICW, L"Message (hex)",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblMsgId, hInst_, nullptr);
    hEditMsg_ = CreateWindowExW(0, WC_EDITW, L"1025",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 0, 0, hParent, (HMENU)kEditMsgId, hInst_, nullptr);

    hLblWp_ = CreateWindowExW(0, WC_STATICW, L"wParam",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblWpId, hInst_, nullptr);
    hEditWp_ = CreateWindowExW(0, WC_EDITW, L"0",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 0, 0, hParent, (HMENU)kEditWpId, hInst_, nullptr);

    hLblLp_ = CreateWindowExW(0, WC_STATICW, L"lParam",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblLpId, hInst_, nullptr);
    hEditLp_ = CreateWindowExW(0, WC_EDITW, L"0",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 0, 0, hParent, (HMENU)kEditLpId, hInst_, nullptr);

    hLblDataId_ = CreateWindowExW(0, WC_STATICW, L"Data (for WM_COPYDATA, text)",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblDataId, hInst_, nullptr);
    hEditData_ = CreateWindowExW(0, WC_EDITW, L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 0, 0, hParent, (HMENU)kEditDataId, hInst_, nullptr);

    SendMessageW(hLblMsg_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hEditMsg_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hLblWp_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hEditWp_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hLblLp_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hEditLp_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hLblDataId_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hEditData_, WM_SETFONT, (WPARAM)hFont, TRUE);

    hBtnInject_ = CreateWindowExW(0, WC_BUTTONW, L"[1] Inject DLL",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 0, 0, hParent, (HMENU)kBtnInjectId, hInst_, nullptr);
    hBtnUninject_ = CreateWindowExW(0, WC_BUTTONW, L"[2] Uninject",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 0, 0, hParent, (HMENU)kBtnUninjectId, hInst_, nullptr);
    hBtnSend_ = CreateWindowExW(0, WC_BUTTONW, L"[3] Post Message (ACK in list)",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 0, 0, hParent, (HMENU)kBtnSendId, hInst_, nullptr);
    hBtnCopy_ = CreateWindowExW(0, WC_BUTTONW, L"[4] Send WM_COPYDATA",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 0, 0, hParent, (HMENU)kBtnCopyId, hInst_, nullptr);
    hBtnUnload_ = CreateWindowExW(0, WC_BUTTONW, L"Auto Unload",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 0, 0, hParent, (HMENU)kBtnUnloadId, hInst_, nullptr);

    SendMessageW(hBtnInject_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hBtnUninject_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hBtnSend_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hBtnCopy_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hBtnUnload_, WM_SETFONT, (WPARAM)hFont, TRUE);

    hLblHookSection_ = CreateWindowExW(0, WC_STATICW, L"[3] API Hook (IAT Hook) - intercept system API calls:",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblHookSectionId, hInst_, nullptr);
    SendMessageW(hLblHookSection_, WM_SETFONT, (WPARAM)hSectionFont, TRUE);

    hLblModuleId_ = CreateWindowExW(0, WC_STATICW, L"Module (e.g. user32.dll)",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblModuleId, hInst_, nullptr);
    hEditModule_ = CreateWindowExW(0, WC_EDITW, L"user32.dll",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 0, 0, hParent, (HMENU)kEditModuleId, hInst_, nullptr);

    hLblProcId_ = CreateWindowExW(0, WC_STATICW, L"Function (e.g. MessageBoxW)",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblProcId, hInst_, nullptr);
    hEditProc_ = CreateWindowExW(0, WC_EDITW, L"MessageBoxW",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 0, 0, hParent, (HMENU)kEditProcId, hInst_, nullptr);

    hLblRedirectId_ = CreateWindowExW(0, WC_STATICW, L"Return Redirect:",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblRedirectId, hInst_, nullptr);
    hComboRedirect_ = CreateWindowExW(0, WC_COMBOBOXW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_BORDER | CBS_DROPDOWNLIST,
        0, 0, 0, 200, hParent, (HMENU)kComboRedirectId, hInst_, nullptr);

    hLblReturnId_ = CreateWindowExW(0, WC_STATICW, L"Custom Return:",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblReturnId, hInst_, nullptr);
    hEditReturn_ = CreateWindowExW(0, WC_EDITW, L"0",
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        0, 0, 0, 0, hParent, (HMENU)kEditReturnId, hInst_, nullptr);

    hBtnApiHook_ = CreateWindowExW(0, WC_BUTTONW, L"[5] Install Hook",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 0, 0, hParent, (HMENU)kBtnApiHookId, hInst_, nullptr);
    hBtnRemoveHook_ = CreateWindowExW(0, WC_BUTTONW, L"[6] Remove Hook",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, 0, 0, hParent, (HMENU)kBtnRemoveHookId, hInst_, nullptr);

    for (int i = 0; i < 6; ++i) {
        SendMessageW(hComboRedirect_, CB_ADDSTRING, 0, (LPARAM)kRedirectNames[i]);
    }
    SendMessageW(hComboRedirect_, CB_SETCURSEL, 0, 0);

    SendMessageW(hLblModuleId_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hEditModule_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hLblProcId_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hEditProc_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hLblRedirectId_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hComboRedirect_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hLblReturnId_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);
    SendMessageW(hEditReturn_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hBtnApiHook_, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessageW(hBtnRemoveHook_, WM_SETFONT, (WPARAM)hFont, TRUE);

    hLblHookListId_ = CreateWindowExW(0, WC_STATICW, L"Installed API Hooks (auto-refresh, shows call count):",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblHookListId, hInst_, nullptr);
    SendMessageW(hLblHookListId_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);

    hApiHookList_ = CreateWindowExW(
        0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 0, 0, hParent, (HMENU)kApiHookListId, hInst_, nullptr);

    LVCOLUMNW hookCol{};
    hookCol.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    hookCol.cx = 60;  hookCol.pszText = (LPWSTR)L"Slot";   hookCol.iSubItem = kHookColSlot;
    ListView_InsertColumn(hApiHookList_, kHookColSlot, &hookCol);
    hookCol.cx = 120; hookCol.pszText = (LPWSTR)L"Module"; hookCol.iSubItem = kHookColModule;
    ListView_InsertColumn(hApiHookList_, kHookColModule, &hookCol);
    hookCol.cx = 150; hookCol.pszText = (LPWSTR)L"Function"; hookCol.iSubItem = kHookColProc;
    ListView_InsertColumn(hApiHookList_, kHookColProc, &hookCol);
    hookCol.cx = 80;  hookCol.pszText = (LPWSTR)L"Calls";  hookCol.iSubItem = kHookColCalls;
    ListView_InsertColumn(hApiHookList_, kHookColCalls, &hookCol);
    hookCol.cx = 80;  hookCol.pszText = (LPWSTR)L"Status"; hookCol.iSubItem = kHookColStatus;
    ListView_InsertColumn(hApiHookList_, kHookColStatus, &hookCol);
    SendMessageW(hApiHookList_, WM_SETFONT, (WPARAM)hFont, TRUE);

    hLblAckListId_ = CreateWindowExW(0, WC_STATICW, L"Message ACK (verification - shows target return value):",
        WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hParent, (HMENU)kLblAckListId, hInst_, nullptr);
    SendMessageW(hLblAckListId_, WM_SETFONT, (WPARAM)hBoldFont, TRUE);

    hAckList_ = CreateWindowExW(
        0, WC_LISTVIEWW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        0, 0, 0, 0, hParent, (HMENU)kAckListId, hInst_, nullptr);

    LVCOLUMNW ackCol{};
    ackCol.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    ackCol.cx = 80;  ackCol.pszText = (LPWSTR)L"MsgID";   ackCol.iSubItem = kAckColMsgId;
    ListView_InsertColumn(hAckList_, kAckColMsgId, &ackCol);
    ackCol.cx = 80;  ackCol.pszText = (LPWSTR)L"PID";     ackCol.iSubItem = kAckColPid;
    ListView_InsertColumn(hAckList_, kAckColPid, &ackCol);
    ackCol.cx = 100; ackCol.pszText = (LPWSTR)L"Message"; ackCol.iSubItem = kAckColMsg;
    ListView_InsertColumn(hAckList_, kAckColMsg, &ackCol);
    ackCol.cx = 100; ackCol.pszText = (LPWSTR)L"Result";  ackCol.iSubItem = kAckColResult;
    ListView_InsertColumn(hAckList_, kAckColResult, &ackCol);
    ackCol.cx = 120; ackCol.pszText = (LPWSTR)L"Time";    ackCol.iSubItem = kAckColTime;
    ListView_InsertColumn(hAckList_, kAckColTime, &ackCol);
    SendMessageW(hAckList_, WM_SETFONT, (WPARAM)hFont, TRUE);

    hLog_ = CreateWindowExW(0, WC_LISTBOXW, nullptr,
        WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
        0, 0, 0, 0, hParent, (HMENU)kLogId, hInst_, nullptr);
    SendMessageW(hLog_, WM_SETFONT, (WPARAM)hFont, TRUE);

    hStatus_ = CreateWindowExW(0, WC_STATICW, L"Ready - select a process and click [1] Inject DLL",
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        0, 0, 0, 0, hParent, (HMENU)kStatusId, hInst_, nullptr);
    SendMessageW(hStatus_, WM_SETFONT, (WPARAM)hFont, TRUE);

    return true;
}

void MainWindow::RefreshProcessList() {
    processes_ = ProcessEnumerator::EnumerateTopLevel();
    ListView_DeleteAllItems(hList_);

    for (size_t i = 0; i < processes_.size(); ++i) {
        const auto& p = processes_[i];
        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = (int)i;
        item.iSubItem = 0;
        item.lParam = (LPARAM)p.hwnd;

        wchar_t buf[64];
        swprintf_s(buf, L"%u", p.pid);
        item.pszText = buf;
        ListView_InsertItem(hList_, &item);

        item.mask = LVIF_TEXT;
        item.iSubItem = kColTitle;
        item.pszText = (LPWSTR)p.title.c_str();
        ListView_SetItem(hList_, &item);

        item.iSubItem = kColClass;
        item.pszText = (LPWSTR)p.className.c_str();
        ListView_SetItem(hList_, &item);

        item.iSubItem = kColProc;
        item.pszText = (LPWSTR)p.processName.c_str();
        ListView_SetItem(hList_, &item);

        const HookStatus* st = injector_->GetStatus(p.tid);
        item.iSubItem = kColStatus;
        item.pszText = (LPWSTR)(st && st->injected ? L"Injected" : L"Idle");
        ListView_SetItem(hList_, &item);
    }

    SetWindowTextW(hStatus_, (L"Processes: " + std::to_wstring(processes_.size())).c_str());
}

const ProcessInfo* MainWindow::GetSelectedProcess() {
    int sel = ListView_GetNextItem(hList_, -1, LVNI_SELECTED);
    if (sel < 0 || sel >= (int)processes_.size()) return nullptr;
    return &processes_[sel];
}

void MainWindow::OnInject() {
    const ProcessInfo* p = GetSelectedProcess();
    if (!p) {
        SetWindowTextW(hStatus_, L"[ERROR] Select a target process first from the list above");
        MessageBoxW(hwnd_, L"Please select a target process from the list first.", L"Warning", MB_OK | MB_ICONWARNING);
        return;
    }
    bool ok = injector_->Inject(p->tid, p->hwnd);
    if (ok) {
        std::wstring status = L"[SUCCESS] DLL injected into PID " + std::to_wstring(p->pid) +
                              L" (" + p->processName + L"). Status will update in list.";
        SetWindowTextW(hStatus_, status.c_str());
    } else {
        SetWindowTextW(hStatus_, L"[FAILED] Injection failed");
    }
    RefreshProcessList();
}

void MainWindow::OnUninject() {
    const ProcessInfo* p = GetSelectedProcess();
    if (!p) return;
    injector_->Uninject(p->tid);
    SetWindowTextW(hStatus_, L"Uninjection requested - check log for confirmation");
    RefreshProcessList();
}

void MainWindow::OnSendMessage() {
    const ProcessInfo* p = GetSelectedProcess();
    if (!p) {
        SetWindowTextW(hStatus_, L"[ERROR] Select a target process first (must be Injected)");
        MessageBoxW(hwnd_, L"Please select and inject a target process first.", L"Warning", MB_OK | MB_ICONWARNING);
        return;
    }

    if (!injector_->IsInjected(p->tid)) {
        SetWindowTextW(hStatus_, L"[ERROR] Process not injected yet. Click [1] Inject DLL first.");
        MessageBoxW(hwnd_, L"Target process is not injected. Inject DLL first!", L"Warning", MB_OK | MB_ICONWARNING);
        return;
    }

    wchar_t buf[64];
    GetWindowTextW(hEditMsg_, buf, 64);
    uint32_t msg = (uint32_t)wcstoul(buf, nullptr, 0);
    GetWindowTextW(hEditWp_, buf, 64);
    WPARAM wp = (WPARAM)wcstoull(buf, nullptr, 0);
    GetWindowTextW(hEditLp_, buf, 64);
    LPARAM lp = (LPARAM)wcstoull(buf, nullptr, 0);

    bool ok = injector_->PostMessage(p->tid, p->hwnd, msg, wp, lp);
    if (ok) {
        std::wostringstream oss;
        oss << L"[SENT] Message 0x" << std::hex << msg
            << L" posted to PID " << std::dec << p->pid
            << L". Check ACK list below for verification.";
        SetWindowTextW(hStatus_, oss.str().c_str());
    } else {
        SetWindowTextW(hStatus_, L"[FAILED] Failed to post message");
    }
}

void MainWindow::OnCopyData() {
    const ProcessInfo* p = GetSelectedProcess();
    if (!p) {
        SetWindowTextW(hStatus_, L"[ERROR] Select a target process first");
        return;
    }

    if (!injector_->IsInjected(p->tid)) {
        SetWindowTextW(hStatus_, L"[ERROR] Process not injected yet");
        return;
    }

    wchar_t data[2048] = {};
    GetWindowTextW(hEditData_, data, 2048);
    std::string utf8;
    for (int i = 0; data[i] != 0; ++i) {
        uint32_t cp = data[i];
        if (cp < 0x80) {
            utf8 += (char)cp;
        } else if (cp < 0x800) {
            utf8 += (char)(0xC0 | (cp >> 6));
            utf8 += (char)(0x80 | (cp & 0x3F));
        } else {
            utf8 += (char)(0xE0 | (cp >> 12));
            utf8 += (char)(0x80 | ((cp >> 6) & 0x3F));
            utf8 += (char)(0x80 | (cp & 0x3F));
        }
    }

    wchar_t buf[64];
    GetWindowTextW(hEditWp_, buf, 64);
    uint32_t dataId = (uint32_t)wcstoul(buf, nullptr, 0);

    bool ok = injector_->SendCopyData(p->tid, p->hwnd,
                                     dataId, utf8.c_str(), (uint32_t)utf8.size());
    if (ok) {
        SetWindowTextW(hStatus_, L"[SENT] WM_COPYDATA sent. Check ACK list for result.");
    } else {
        SetWindowTextW(hStatus_, L"[FAILED] Failed to send WM_COPYDATA");
    }
}

void MainWindow::OnRequestUnload() {
    const ProcessInfo* p = GetSelectedProcess();
    if (!p) return;
    injector_->RequestUnload(p->tid, p->hwnd);
    SetWindowTextW(hStatus_, L"Auto unload requested");
    RefreshProcessList();
}

void MainWindow::OnAutoUnload() {
    SharedMemory* shm = shm_->Get();
    if (!shm) return;
    for (uint32_t i = 0; i < shm->injectedCount; ++i) {
        if (shm->injected[i].injected) {
            shm->injected[i].unloadRequested = 1;
            PostThreadMessageW(shm->injected[i].tid, kRequestUnloadMsg, 0, 0);
        }
    }
    RefreshProcessList();
}

void MainWindow::OnInstallApiHook() {
    const ProcessInfo* p = GetSelectedProcess();
    if (!p) {
        SetWindowTextW(hStatus_, L"[ERROR] Select a target process first");
        MessageBoxW(hwnd_, L"Please select a target process from the list.", L"Warning", MB_OK | MB_ICONWARNING);
        return;
    }

    if (!injector_->IsInjected(p->tid)) {
        SetWindowTextW(hStatus_, L"[ERROR] Process not injected. Inject DLL first!");
        MessageBoxW(hwnd_, L"Target process is not injected. Inject DLL first!", L"Warning", MB_OK | MB_ICONWARNING);
        return;
    }

    wchar_t moduleName[64] = {};
    GetWindowTextW(hEditModule_, moduleName, 64);

    char procName[128] = {};
    wchar_t wProcName[128] = {};
    GetWindowTextW(hEditProc_, wProcName, 128);
    for (int i = 0; wProcName[i] && i < 127; ++i) {
        procName[i] = (char)wProcName[i];
    }

    if (procName[0] == 0) {
        SetWindowTextW(hStatus_, L"[ERROR] Function name is required");
        return;
    }

    int redirectIdx = (int)SendMessageW(hComboRedirect_, CB_GETCURSEL, 0, 0);
    ApiHookRedirect redirect = (ApiHookRedirect)redirectIdx;

    wchar_t returnBuf[32] = {};
    GetWindowTextW(hEditReturn_, returnBuf, 32);
    uintptr_t customReturn = (uintptr_t)wcstoull(returnBuf, nullptr, 0);

    bool ok = injector_->InstallApiHook(p->tid, moduleName, procName, redirect, customReturn);
    if (ok) {
        std::wostringstream oss;
        oss << L"[HOOK] Request sent to hook " << moduleName << L"!" << wProcName
            << L" with redirect mode: " << kRedirectNames[redirectIdx]
            << L". Check API Hook list for status (auto-refresh).";
        SetWindowTextW(hStatus_, oss.str().c_str());
    } else {
        SetWindowTextW(hStatus_, L"[FAILED] Failed to send hook request");
    }
}

void MainWindow::OnRemoveApiHook() {
    const ProcessInfo* p = GetSelectedProcess();
    if (!p) {
        SetWindowTextW(hStatus_, L"[ERROR] Select a target process first");
        return;
    }

    int sel = ListView_GetNextItem(hApiHookList_, -1, LVNI_SELECTED);
    if (sel < 0) {
        SetWindowTextW(hStatus_, L"[ERROR] Select an API hook from the list below to remove");
        MessageBoxW(hwnd_, L"Select an API hook from the API Hooks list first.", L"Warning", MB_OK | MB_ICONWARNING);
        return;
    }

    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = sel;
    ListView_GetItem(hApiHookList_, &item);
    uint32_t slot = (uint32_t)item.lParam;

    bool ok = injector_->RemoveApiHook(p->tid, slot);
    if (ok) {
        SetWindowTextW(hStatus_, L"[HOOK] Remove request sent. List will update.");
    } else {
        SetWindowTextW(hStatus_, L"[FAILED] Failed to send remove request");
    }
}

void MainWindow::OnRefreshAcks() {
    auto acks = injector_->GetPendingAcks();
    for (const auto& ack : acks) {
        AppendAck(ack);
    }

    apiHooks_ = injector_->GetApiHookStates();
    ListView_DeleteAllItems(hApiHookList_);
    for (size_t i = 0; i < apiHooks_.size(); ++i) {
        const auto& hook = apiHooks_[i];
        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = (int)i;
        item.iSubItem = 0;
        item.lParam = (LPARAM)hook.slot;

        wchar_t buf[64];
        swprintf_s(buf, L"%u", hook.slot);
        item.pszText = buf;
        ListView_InsertItem(hApiHookList_, &item);

        item.mask = LVIF_TEXT;
        item.iSubItem = kHookColModule;
        item.pszText = (LPWSTR)hook.moduleName;
        ListView_SetItem(hApiHookList_, &item);

        wchar_t wProc[128] = {};
        for (int j = 0; hook.procName[j] && j < 127; ++j) {
            wProc[j] = (wchar_t)hook.procName[j];
        }
        item.iSubItem = kHookColProc;
        item.pszText = wProc;
        ListView_SetItem(hApiHookList_, &item);

        swprintf_s(buf, L"%u", hook.callCount);
        item.iSubItem = kHookColCalls;
        item.pszText = buf;
        ListView_SetItem(hApiHookList_, &item);

        item.iSubItem = kHookColStatus;
        item.pszText = (LPWSTR)(hook.installed ? L"[ACTIVE]" : L"Inactive");
        ListView_SetItem(hApiHookList_, &item);
    }
}

void MainWindow::AppendLog(const LogEntry& e) {
    if (!g_self) return;
    if (g_self->hwnd_ != hwnd_) return;

    std::lock_guard<std::mutex> lk(logMtx_);

    wchar_t ts[64];
    __time64_t sec = (__time64_t)(e.timestamp / 1000);
    struct tm t{};
    _gmtime64_s(&t, &sec);
    swprintf_s(ts, L"%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);

    const wchar_t* kind = L"INFO";
    switch (e.kind) {
        case LogKind::Sent:     kind = L"SENT"; break;
        case LogKind::Intercept: kind = L"INTR"; break;
        case LogKind::Error:    kind = L"ERR "; break;
        case LogKind::Status:   kind = L"STAT"; break;
        case LogKind::ApiHook:  kind = L"HOOK"; break;
        case LogKind::Ack:      kind = L"ACK "; break;
        default: break;
    }

    std::wostringstream oss;
    oss << L"[" << ts << L"][" << kind << L"] PID:" << e.pid
        << L" TID:" << e.tid
        << L" MSG:0x" << std::hex << e.message
        << L" WP:0x" << e.wparam
        << L" LP:0x" << e.lparam;
    if (e.retval) oss << L" RET:0x" << e.retval;
    if (e.msgId) oss << L" ID:" << std::dec << e.msgId;
    if (e.text[0]) oss << L" " << e.text;

    std::wstring line = oss.str();
    int idx = ListBox_AddString(hLog_, line.c_str());
    ListBox_SetCurSel(hLog_, idx);

    while (ListBox_GetCount(hLog_) > 1000) {
        ListBox_DeleteString(hLog_, 0);
    }
}

void MainWindow::AppendAck(const MessageAck& ack) {
    if (!g_self) return;
    if (g_self->hwnd_ != hwnd_) return;

    std::lock_guard<std::mutex> lk(ackMtx_);

    LVITEMW item{};
    item.mask = LVIF_TEXT;
    item.iItem = 0;

    wchar_t buf[64];
    swprintf_s(buf, L"%u", ack.msgId);
    item.pszText = buf;
    ListView_InsertItem(hAckList_, &item);

    swprintf_s(buf, L"%u", ack.pid);
    item.iSubItem = kAckColPid;
    item.pszText = buf;
    ListView_SetItem(hAckList_, &item);

    swprintf_s(buf, L"0x%04X", ack.message);
    item.iSubItem = kAckColMsg;
    item.pszText = buf;
    ListView_SetItem(hAckList_, &item);

    swprintf_s(buf, L"0x%llX", (unsigned long long)ack.result);
    item.iSubItem = kAckColResult;
    item.pszText = buf;
    ListView_SetItem(hAckList_, &item);

    __time64_t sec = (__time64_t)(ack.ackTime / 1000);
    struct tm t{};
    _gmtime64_s(&t, &sec);
    swprintf_s(buf, L"%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    item.iSubItem = kAckColTime;
    item.pszText = buf;
    ListView_SetItem(hAckList_, &item);

    while (ListView_GetItemCount(hAckList_) > 100) {
        ListView_DeleteItem(hAckList_, ListView_GetItemCount(hAckList_) - 1);
    }
}

} // namespace pmi
