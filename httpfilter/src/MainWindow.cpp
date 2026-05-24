#include "MainWindow.h"
#include <commctrl.h>
#include <commdlg.h>
#pragma comment(lib, "comctl32.lib")

MainWindow& MainWindow::instance() {
    static MainWindow inst;
    return inst;
}

MainWindow::MainWindow() : m_hwnd(nullptr), m_toolbar(nullptr), m_statusBar(nullptr),
    m_splitter(nullptr), m_capturing(false), m_splitterPos(300), m_draggingSplitter(false) {
}

MainWindow::~MainWindow() {
    if (m_capturing) {
        SystemProxy::instance().restoreProxy();
        m_proxyServer.stop();
    }
}

bool MainWindow::create(HINSTANCE hInstance, int nCmdShow) {
    registerClass(hInstance);

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_TAB_CLASSES | ICC_BAR_CLASSES;
    InitCommonControlsEx(&icex);

    m_hwnd = CreateWindowEx(0, L"HttpFilterClass", L"HTTP Filter - HTTP/HTTPS 抓包工具",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
        NULL, NULL, hInstance, NULL);

    if (!m_hwnd) return false;

    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, (LONG_PTR)this);

    createControls();
    createMenu();

    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);

    toggleCapture();

    return true;
}

void MainWindow::registerClass(HINSTANCE hInstance) {
    WNDCLASSEX wc = {0};
    wc.cbSize        = sizeof(WNDCLASSEX);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"HttpFilterClass";
    wc.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm       = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassEx(&wc);
}

void MainWindow::createControls() {
    createToolbar();

    RECT rc;
    GetClientRect(m_hwnd, &rc);

    RECT toolbarRect;
    GetWindowRect(m_toolbar, &toolbarRect);
    int toolbarHeight = toolbarRect.bottom - toolbarRect.top;
    int statusHeight = 24;
    int clientHeight = rc.bottom - rc.top - toolbarHeight - statusHeight;

    m_requestList.create(m_hwnd, 0, toolbarHeight, rc.right - rc.left, m_splitterPos);

    m_detailView.create(m_hwnd, 0, toolbarHeight + m_splitterPos + 4,
        rc.right - rc.left, clientHeight - m_splitterPos - 4);

    m_statusBar = CreateWindowEx(0, STATUSCLASSNAME, L"",
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0, m_hwnd, NULL, GetModuleHandle(NULL), NULL);

    int parts[] = {200, 400, -1};
    SendMessage(m_statusBar, SB_SETPARTS, 3, (LPARAM)parts);
    SendMessage(m_statusBar, SB_SETTEXT, 0, (LPARAM)L"就绪");
    SendMessage(m_statusBar, SB_SETTEXT, 1, (LPARAM)L"代理端口: 8888");
    SendMessage(m_statusBar, SB_SETTEXT, 2, (LPARAM)L"已捕获: 0 个请求");
}

void MainWindow::createToolbar() {
    m_toolbar = CreateWindowEx(0, TOOLBARCLASSNAME, L"",
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_LIST,
        0, 0, 0, 0, m_hwnd, NULL, GetModuleHandle(NULL), NULL);

    SendMessage(m_toolbar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);

    TBBUTTON tbb[5] = {0};

    tbb[0].iBitmap   = 0;
    tbb[0].idCommand = ID_TOOLBAR_CAPTURE;
    tbb[0].fsState   = TBSTATE_ENABLED;
    tbb[0].fsStyle   = TBSTYLE_BUTTON;
    tbb[0].iString   = (INT_PTR)L"捕获";

    tbb[1].iBitmap   = 0;
    tbb[1].idCommand = ID_TOOLBAR_CLEAR;
    tbb[1].fsState   = TBSTATE_ENABLED;
    tbb[1].fsStyle   = TBSTYLE_BUTTON;
    tbb[1].iString   = (INT_PTR)L"清除";

    tbb[2].iBitmap   = 0;
    tbb[2].idCommand = ID_TOOLBAR_SAVE;
    tbb[2].fsState   = TBSTATE_ENABLED;
    tbb[2].fsStyle   = TBSTYLE_BUTTON;
    tbb[2].iString   = (INT_PTR)L"保存";

    tbb[3].iBitmap   = 0;
    tbb[3].idCommand = ID_TOOLBAR_REPLAY;
    tbb[3].fsState   = TBSTATE_ENABLED;
    tbb[3].fsStyle   = TBSTYLE_BUTTON;
    tbb[3].iString   = (INT_PTR)L"重放";

    tbb[4].iBitmap   = 0;
    tbb[4].idCommand = ID_TOOLBAR_FILTER;
    tbb[4].fsState   = TBSTATE_ENABLED;
    tbb[4].fsStyle   = TBSTYLE_BUTTON;
    tbb[4].iString   = (INT_PTR)L"过滤";

    SendMessage(m_toolbar, TB_ADDBUTTONS, 5, (LPARAM)tbb);
    SendMessage(m_toolbar, TB_AUTOSIZE, 0, 0);
}

void MainWindow::createMenu() {
    HMENU hMenu = CreateMenu();

    HMENU hFileMenu = CreatePopupMenu();
    AppendMenu(hFileMenu, MF_STRING, ID_TOOLBAR_SAVE, L"导出HAR...");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, IDCANCEL, L"退出");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, L"文件");

    HMENU hEditMenu = CreatePopupMenu();
    AppendMenu(hEditMenu, MF_STRING, ID_TOOLBAR_CLEAR, L"清除列表");
    AppendMenu(hEditMenu, MF_STRING, ID_TOOLBAR_REPLAY, L"重放请求");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, L"编辑");

    HMENU hViewMenu = CreatePopupMenu();
    AppendMenu(hViewMenu, MF_STRING, ID_TOOLBAR_FILTER, L"过滤器...");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hViewMenu, L"视图");

    SetMenu(m_hwnd, hMenu);
}

LRESULT CALLBACK MainWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* pThis = (MainWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    if (pThis) {
        return pThis->handleMessage(msg, wParam, lParam);
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT MainWindow::handleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_SIZE:
            onSize(wParam, lParam);
            break;
        case WM_COMMAND:
            onCommand(wParam, lParam);
            break;
        case WM_NOTIFY:
            onNotify(wParam, lParam);
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(m_hwnd, &ps);
            RECT rc;
            GetClientRect(m_hwnd, &rc);
            int toolbarHeight = getToolbarHeight();
            RECT splitterRect = {0, toolbarHeight + m_splitterPos, rc.right, toolbarHeight + m_splitterPos + 4};
            FillRect(hdc, &splitterRect, (HBRUSH)GetStockObject(GRAY_BRUSH));
            EndPaint(m_hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR: {
            if (LOWORD(lParam) == HTCLIENT) {
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(m_hwnd, &pt);
                RECT rc;
                GetClientRect(m_hwnd, &rc);
                int toolbarHeight = getToolbarHeight();
                if (pt.y >= toolbarHeight + m_splitterPos - 5 && pt.y <= toolbarHeight + m_splitterPos + 9) {
                    SetCursor(LoadCursor(NULL, IDC_SIZENS));
                    return TRUE;
                }
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            POINT pt = {LOWORD(lParam), HIWORD(lParam)};
            int toolbarHeight = getToolbarHeight();
            if (pt.y >= toolbarHeight + m_splitterPos - 5 && pt.y <= toolbarHeight + m_splitterPos + 9) {
                m_draggingSplitter = true;
                SetCapture(m_hwnd);
            }
            break;
        }
        case WM_LBUTTONUP: {
            if (m_draggingSplitter) {
                m_draggingSplitter = false;
                ReleaseCapture();
                updateLayout();
                InvalidateRect(m_hwnd, NULL, TRUE);
            }
            break;
        }
        case WM_MOUSEMOVE: {
            if (m_draggingSplitter) {
                POINT pt = {LOWORD(lParam), HIWORD(lParam)};
                RECT rc;
                GetClientRect(m_hwnd, &rc);
                int toolbarHeight = getToolbarHeight();
                int newPos = pt.y - toolbarHeight;
                if (newPos >= 100 && newPos <= rc.bottom - toolbarHeight - 100) {
                    m_splitterPos = newPos;
                    updateLayout();
                    InvalidateRect(m_hwnd, NULL, TRUE);
                }
            }
            break;
        }
        case WM_REQUEST_ADDED:
            updateUI();
            break;
        case WM_CLOSE:
            onClose();
            break;
        case WM_DESTROY:
            onDestroy();
            break;
        default:
            return DefWindowProc(m_hwnd, msg, wParam, lParam);
    }
    return 0;
}

int MainWindow::getToolbarHeight() const {
    if (!m_toolbar) return 30;
    RECT toolbarRect;
    GetWindowRect(m_toolbar, &toolbarRect);
    return toolbarRect.bottom - toolbarRect.top;
}

void MainWindow::onSize(WPARAM wParam, LPARAM lParam) {
    if (wParam == SIZE_MINIMIZED) return;

    RECT rc;
    GetClientRect(m_hwnd, &rc);

    if (m_toolbar) {
        SendMessage(m_toolbar, WM_SIZE, 0, 0);
    }

    if (m_statusBar) {
        SendMessage(m_statusBar, WM_SIZE, 0, 0);
    }

    int toolbarHeight = getToolbarHeight();
    if (rc.bottom - rc.top - toolbarHeight - 24 < m_splitterPos) {
        m_splitterPos = max(100, rc.bottom - rc.top - toolbarHeight - 100);
    }

    updateLayout();
    InvalidateRect(m_hwnd, NULL, TRUE);
}

void MainWindow::updateLayout() {
    RECT rc;
    GetClientRect(m_hwnd, &rc);

    int toolbarHeight = getToolbarHeight();
    int statusHeight = 24;
    int clientHeight = rc.bottom - rc.top - toolbarHeight - statusHeight;

    if (m_splitterPos > clientHeight - 100) {
        m_splitterPos = clientHeight - 100;
    }

    SetWindowPos(m_requestList.getHandle(), NULL, 0, toolbarHeight,
        rc.right - rc.left, m_splitterPos, SWP_NOZORDER);

    m_detailView.updateSize(0, toolbarHeight + m_splitterPos + 4,
        rc.right - rc.left, clientHeight - m_splitterPos - 4);
}

void MainWindow::onCommand(WPARAM wParam, LPARAM lParam) {
    switch (LOWORD(wParam)) {
        case ID_TOOLBAR_CAPTURE:
            toggleCapture();
            break;
        case ID_TOOLBAR_CLEAR:
            clearAll();
            break;
        case ID_TOOLBAR_SAVE:
            saveToHar();
            break;
        case ID_TOOLBAR_REPLAY:
            replaySelected();
            break;
        case ID_TOOLBAR_FILTER:
            showFilterDialog();
            break;
        case IDCANCEL:
            onClose();
            break;
    }
}

void MainWindow::onNotify(WPARAM wParam, LPARAM lParam) {
    LPNMHDR lpnmhdr = (LPNMHDR)lParam;

    if (lpnmhdr->code == TCN_SELCHANGE) {
        m_detailView.showTransaction(nullptr);
    }

    if (lpnmhdr->code == LVN_ITEMCHANGED) {
        LPNMLISTVIEW pnmlv = (LPNMLISTVIEW)lParam;
        if (pnmlv->uChanged & LVIF_STATE) {
            int sel = m_requestList.getSelectedIndex();
            if (sel >= 0) {
                const HttpTransaction* tx = m_requestList.getTransaction(sel);
                m_detailView.showTransaction(tx);
            }
        }
    }

    if (lpnmhdr->code == TCN_SELCHANGE) {
        int sel = TabCtrl_GetCurSel(lpnmhdr->hwndFrom);
        ShowWindow(m_detailView.getHandle(), sel == 0 ? SW_SHOW : SW_HIDE);
    }
}

void MainWindow::toggleCapture() {
    if (!m_capturing) {
        if (m_proxyServer.start(PROXY_PORT)) {
            SystemProxy::instance().setProxy(PROXY_PORT);
            m_capturing = true;

            m_proxyServer.setTransactionCallback([this](const HttpTransaction& tx) {
                onTransactionAdded(tx);
            });

            SendMessage(m_statusBar, SB_SETTEXT, 0, (LPARAM)L"正在捕获...");
        }
    } else {
        SystemProxy::instance().restoreProxy();
        m_proxyServer.stop();
        m_capturing = false;
        SendMessage(m_statusBar, SB_SETTEXT, 0, (LPARAM)L"已停止");
    }
}

void MainWindow::clearAll() {
    m_requestList.clear();
    m_detailView.clear();
    m_proxyServer.clearTransactions();
    SendMessage(m_statusBar, SB_SETTEXT, 2, (LPARAM)L"已捕获: 0 个请求");
}

void MainWindow::saveToHar() {
    wchar_t szFile[MAX_PATH] = {0};
    OPENFILENAME ofn = {0};
    ofn.lStructSize = sizeof(OPENFILENAME);
    ofn.hwndOwner = m_hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"HAR Files (*.har)\0*.har\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrDefExt = L"har";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

    if (GetSaveFileName(&ofn)) {
        std::vector<HttpTransaction> txs;
        for (size_t i = 0; i < m_proxyServer.getTransactionCount(); i++) {
            const HttpTransaction* tx = m_proxyServer.getTransaction(i);
            if (tx) {
                txs.push_back(*tx);
            }
        }

        std::string har = HarExporter::exportToHar(txs);

        std::string filename = to_string(szFile);
        FILE* fp = fopen(filename.c_str(), "wb");
        if (fp) {
            fwrite(har.c_str(), 1, har.size(), fp);
            fclose(fp);
            MessageBox(m_hwnd, L"导出成功", L"提示", MB_OK | MB_ICONINFORMATION);
        }
    }
}

void MainWindow::replaySelected() {
    int sel = m_requestList.getSelectedIndex();
    if (sel >= 0) {
        m_proxyServer.replayTransaction((size_t)sel);
        MessageBox(m_hwnd, L"请求已重放", L"提示", MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBox(m_hwnd, L"请先选择一个请求", L"提示", MB_OK | MB_ICONWARNING);
    }
}

void MainWindow::onTransactionAdded(const HttpTransaction& tx) {
    std::lock_guard<std::mutex> lock(m_uiMutex);
    m_pendingTransactions.push_back(tx);
    PostMessage(m_hwnd, WM_REQUEST_ADDED, 0, 0);
}

void MainWindow::updateUI() {
    std::lock_guard<std::mutex> lock(m_uiMutex);

    for (const auto& tx : m_pendingTransactions) {
        m_requestList.addTransaction(tx);
    }
    m_pendingTransactions.clear();

    wchar_t buf[64];
    swprintf_s(buf, L"已捕获: %zu 个请求", m_proxyServer.getTransactionCount());
    SendMessage(m_statusBar, SB_SETTEXT, 2, (LPARAM)buf);
}

void MainWindow::onClose() {
    if (m_capturing) {
        SystemProxy::instance().restoreProxy();
        m_proxyServer.stop();
    }
    DestroyWindow(m_hwnd);
}

void MainWindow::onDestroy() {
    PostQuitMessage(0);
}

struct FilterDialogData {
    MainWindow* mainWindow;
    HWND hHostEdit;
    HWND hMethodEdit;
    HWND hStatusEdit;
    HWND hUrlEdit;
    HWND hEnableCheck;
    HWND hOkBtn;
    HWND hCancelBtn;
};

LRESULT CALLBACK FilterWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    FilterDialogData* pData = (FilterDialogData*)GetWindowLongPtr(hwnd, GWLP_USERDATA);

    switch (msg) {
        case WM_CREATE: {
            pData = new FilterDialogData();
            pData->mainWindow = (MainWindow*)((LPCREATESTRUCT)lParam)->lpCreateParams;
            SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)pData);

            HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

            CreateWindowW(L"STATIC", L"主机名包含:", WS_CHILD | WS_VISIBLE, 20, 20, 100, 20, hwnd, NULL, NULL, NULL);
            pData->hHostEdit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 18, 250, 24, hwnd, (HMENU)IDC_FILTER_HOST, NULL, NULL);
            SendMessage(pData->hHostEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

            CreateWindowW(L"STATIC", L"方法包含:", WS_CHILD | WS_VISIBLE, 20, 55, 100, 20, hwnd, NULL, NULL, NULL);
            pData->hMethodEdit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 53, 250, 24, hwnd, (HMENU)IDC_FILTER_METHOD, NULL, NULL);
            SendMessage(pData->hMethodEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

            CreateWindowW(L"STATIC", L"状态码包含:", WS_CHILD | WS_VISIBLE, 20, 90, 100, 20, hwnd, NULL, NULL, NULL);
            pData->hStatusEdit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 88, 250, 24, hwnd, (HMENU)IDC_FILTER_STATUS, NULL, NULL);
            SendMessage(pData->hStatusEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

            CreateWindowW(L"STATIC", L"URL包含:", WS_CHILD | WS_VISIBLE, 20, 125, 100, 20, hwnd, NULL, NULL, NULL);
            pData->hUrlEdit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 130, 123, 250, 24, hwnd, (HMENU)IDC_FILTER_URL, NULL, NULL);
            SendMessage(pData->hUrlEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

            pData->hEnableCheck = CreateWindowW(L"BUTTON", L"启用过滤", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 20, 160, 150, 25, hwnd, (HMENU)IDC_FILTER_ENABLE, NULL, NULL);
            SendMessage(pData->hEnableCheck, WM_SETFONT, (WPARAM)hFont, TRUE);

            pData->hOkBtn = CreateWindowW(L"BUTTON", L"确定", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 220, 195, 80, 28, hwnd, (HMENU)IDOK, NULL, NULL);
            SendMessage(pData->hOkBtn, WM_SETFONT, (WPARAM)hFont, TRUE);

            pData->hCancelBtn = CreateWindowW(L"BUTTON", L"取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 310, 195, 80, 28, hwnd, (HMENU)IDCANCEL, NULL, NULL);
            SendMessage(pData->hCancelBtn, WM_SETFONT, (WPARAM)hFont, TRUE);

            if (pData->mainWindow) {
                const MainWindow::FilterSettings& settings = pData->mainWindow->getFilterSettings();
                SetWindowText(pData->hHostEdit, settings.host.c_str());
                SetWindowText(pData->hMethodEdit, settings.method.c_str());
                SetWindowText(pData->hStatusEdit, settings.status.c_str());
                SetWindowText(pData->hUrlEdit, settings.url.c_str());
                SendMessage(pData->hEnableCheck, BM_SETCHECK, settings.enabled ? BST_CHECKED : BST_UNCHECKED, 0);
            }

            return 0;
        }
        case WM_COMMAND: {
            if (LOWORD(wParam) == IDOK) {
                if (pData && pData->mainWindow) {
                    wchar_t buf[256];
                    MainWindow::FilterSettings settings;
                    GetWindowText(pData->hHostEdit, buf, 256);
                    settings.host = buf;
                    GetWindowText(pData->hMethodEdit, buf, 256);
                    settings.method = buf;
                    GetWindowText(pData->hStatusEdit, buf, 256);
                    settings.status = buf;
                    GetWindowText(pData->hUrlEdit, buf, 256);
                    settings.url = buf;
                    settings.enabled = SendMessage(pData->hEnableCheck, BM_GETCHECK, 0, 0) == BST_CHECKED;
                    pData->mainWindow->setFilterSettings(settings);
                }
                DestroyWindow(hwnd);
                return 0;
            } else if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (pData) {
                delete pData;
            }
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void MainWindow::showFilterDialog() {
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = FilterWindowProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"FilterDialogClass";
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    RECT rcOwner;
    GetWindowRect(m_hwnd, &rcOwner);
    int x = rcOwner.left + (rcOwner.right - rcOwner.left - 400) / 2;
    int y = rcOwner.top + (rcOwner.bottom - rcOwner.top - 280) / 2;

    HWND hDlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_WINDOWEDGE,
        L"FilterDialogClass", L"过滤设置",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME,
        x, y, 410, 280, m_hwnd, NULL, GetModuleHandle(NULL), this);

    ShowWindow(hDlg, SW_SHOW);
    UpdateWindow(hDlg);

    MSG msg;
    while (IsWindow(hDlg) && GetMessage(&msg, NULL, 0, 0)) {
        if (!IsDialogMessage(hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    UnregisterClassW(L"FilterDialogClass", GetModuleHandle(NULL));
}

bool MainWindow::matchesFilter(const HttpTransaction& tx) const {
    if (!m_filterSettings.enabled) return true;

    if (!m_filterSettings.host.empty()) {
        std::wstring host = to_wstring(tx.getHost());
        if (host.find(m_filterSettings.host) == std::wstring::npos) {
            return false;
        }
    }

    if (!m_filterSettings.method.empty()) {
        std::wstring method = to_wstring(tx.getMethod());
        if (method.find(m_filterSettings.method) == std::wstring::npos) {
            return false;
        }
    }

    if (!m_filterSettings.status.empty() && tx.hasResponse) {
        std::wstring status = std::to_wstring(tx.getStatusCode());
        if (status.find(m_filterSettings.status) == std::wstring::npos) {
            return false;
        }
    }

    if (!m_filterSettings.url.empty()) {
        std::wstring url = to_wstring(tx.getUrl());
        if (url.find(m_filterSettings.url) == std::wstring::npos) {
            return false;
        }
    }

    return true;
}

void MainWindow::applyFilter() {
    m_requestList.clear();
    for (size_t i = 0; i < m_proxyServer.getTransactionCount(); i++) {
        const HttpTransaction* tx = m_proxyServer.getTransaction(i);
        if (tx && matchesFilter(*tx)) {
            m_requestList.addTransaction(*tx);
        }
    }
}
