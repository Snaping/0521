#include "gui.h"
#include "proxy_server.h"
#include "auth.h"
#include "filter.h"
#include "traffic.h"
#include "logger.h"

HWND g_hwndTab;
HWND g_hwndConnections;
HWND g_hwndTraffic;
HWND g_hwndLog;
HWND g_hwndStartBtn;
HWND g_hwndStopBtn;
HWND g_hwndPortEdit;
HWND g_hwndHttpPortEdit;
HWND g_hwndUserEdit;
HWND g_hwndPassEdit;
HWND g_hwndAuthCheck;
HWND g_hwndBlacklistCheck;
HWND g_hwndWhitelistCheck;
HWND g_hwndRateLimitCheck;
HWND g_hwndUploadLimit;
HWND g_hwndDownloadLimit;
HWND g_hwndBlacklistEdit;
HWND g_hwndWhitelistEdit;

std::deque<__int64> g_uploadHistory;
std::deque<__int64> g_downloadHistory;
const int MAX_HISTORY = 60;

static std::vector<HWND> g_configControls;

static void SwitchTab(HWND hwnd, int tabIndex) {
    ShowWindow(g_hwndConnections, SW_HIDE);
    ShowWindow(g_hwndTraffic, SW_HIDE);
    for (HWND h : g_configControls) {
        ShowWindow(h, SW_HIDE);
    }
    ShowWindow(g_hwndLog, SW_HIDE);
    
    switch (tabIndex) {
        case 0:
            ShowWindow(g_hwndConnections, SW_SHOW);
            break;
        case 1:
            ShowWindow(g_hwndTraffic, SW_SHOW);
            InvalidateRect(g_hwndTraffic, NULL, TRUE);
            break;
        case 2:
            for (HWND h : g_configControls) {
                ShowWindow(h, SW_SHOW);
            }
            break;
        case 3:
            ShowWindow(g_hwndLog, SW_SHOW);
            break;
    }
}

LRESULT CALLBACK ProxyGUI::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            CreateControls(hwnd);
            break;
            
        case WM_UPDATE_CONNECTIONS:
            UpdateConnectionsList();
            break;
            
        case WM_UPDATE_TRAFFIC:
            UpdateTrafficChart();
            InvalidateRect(g_hwndTraffic, NULL, TRUE);
            break;
            
        case WM_ADD_LOG: {
            COPYDATASTRUCT* cds = (COPYDATASTRUCT*)lParam;
            if (cds && cds->lpData) {
                AddLogMessage((const char*)cds->lpData);
            }
            break;
        }
            
        case WM_DRAWITEM: {
            DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
            if (dis->CtlID == IDC_TRAFFIC_CHART) {
                DrawTrafficChart(hwnd, dis->hDC);
            }
            break;
        }
            
        case WM_NOTIFY: {
            LPNMHDR lpnmhdr = (LPNMHDR)lParam;
            if (lpnmhdr->code == TCN_SELCHANGE) {
                int tabIndex = TabCtrl_GetCurSel(g_hwndTab);
                SwitchTab(hwnd, tabIndex);
            }
            break;
        }
            
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_START_BUTTON:
                    OnStart(hwnd);
                    break;
                case IDC_STOP_BUTTON:
                    OnStop(hwnd);
                    break;
                case IDC_ADD_BLACKLIST: {
                    char item[256];
                    GetWindowText(g_hwndBlacklistEdit, item, sizeof(item));
                    if (strlen(item) > 0) {
                        FilterManager::GetInstance().AddToBlacklist(item);
                        SetWindowText(g_hwndBlacklistEdit, "");
                    }
                    break;
                }
                case IDC_REMOVE_BLACKLIST: {
                    char item[256];
                    GetWindowText(g_hwndBlacklistEdit, item, sizeof(item));
                    if (strlen(item) > 0) {
                        FilterManager::GetInstance().RemoveFromBlacklist(item);
                        SetWindowText(g_hwndBlacklistEdit, "");
                    }
                    break;
                }
                case IDC_ADD_WHITELIST: {
                    char item[256];
                    GetWindowText(g_hwndWhitelistEdit, item, sizeof(item));
                    if (strlen(item) > 0) {
                        FilterManager::GetInstance().AddToWhitelist(item);
                        SetWindowText(g_hwndWhitelistEdit, "");
                    }
                    break;
                }
                case IDC_REMOVE_WHITELIST: {
                    char item[256];
                    GetWindowText(g_hwndWhitelistEdit, item, sizeof(item));
                    if (strlen(item) > 0) {
                        FilterManager::GetInstance().RemoveFromWhitelist(item);
                        SetWindowText(g_hwndWhitelistEdit, "");
                    }
                    break;
                }
            }
            break;
            
        case WM_CLOSE:
            ProxyServer::GetInstance().Stop();
            DestroyWindow(hwnd);
            break;
            
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
            
        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

void ProxyGUI::CreateControls(HWND hwnd) {
    g_hwndTab = CreateWindow(WC_TABCONTROL, "", WS_CHILD | WS_VISIBLE,
                             10, 10, 760, 520, hwnd, (HMENU)IDC_TAB_CONTROL, 
                             GetModuleHandle(NULL), NULL);
    
    TCITEM tie;
    tie.mask = TCIF_TEXT;
    
    tie.pszText = "Connections";
    TabCtrl_InsertItem(g_hwndTab, 0, &tie);
    
    tie.pszText = "Traffic";
    TabCtrl_InsertItem(g_hwndTab, 1, &tie);
    
    tie.pszText = "Config";
    TabCtrl_InsertItem(g_hwndTab, 2, &tie);
    
    tie.pszText = "Logs";
    TabCtrl_InsertItem(g_hwndTab, 3, &tie);
    
    RECT tabRect;
    TabCtrl_GetItemRect(g_hwndTab, 0, &tabRect);
    int tabHeight = tabRect.bottom - tabRect.top + 10;
    
    g_hwndConnections = CreateWindow(WC_LISTVIEW, "", 
                                     WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
                                     20, 50 + tabHeight, 740, 400, hwnd, (HMENU)IDC_CONNECTIONS_LIST,
                                     GetModuleHandle(NULL), NULL);
    
    LVCOLUMN lvc;
    lvc.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
    
    lvc.iSubItem = 0;
    lvc.pszText = "ID";
    lvc.cx = 50;
    lvc.fmt = LVCFMT_LEFT;
    ListView_InsertColumn(g_hwndConnections, 0, &lvc);
    
    lvc.iSubItem = 1;
    lvc.pszText = "Type";
    lvc.cx = 80;
    ListView_InsertColumn(g_hwndConnections, 1, &lvc);
    
    lvc.iSubItem = 2;
    lvc.pszText = "Client IP";
    lvc.cx = 120;
    ListView_InsertColumn(g_hwndConnections, 2, &lvc);
    
    lvc.iSubItem = 3;
    lvc.pszText = "Target";
    lvc.cx = 250;
    ListView_InsertColumn(g_hwndConnections, 3, &lvc);
    
    lvc.iSubItem = 4;
    lvc.pszText = "Upload";
    lvc.cx = 100;
    ListView_InsertColumn(g_hwndConnections, 4, &lvc);
    
    lvc.iSubItem = 5;
    lvc.pszText = "Download";
    lvc.cx = 100;
    ListView_InsertColumn(g_hwndConnections, 5, &lvc);
    
    g_hwndTraffic = CreateWindow("STATIC", "", WS_CHILD | SS_OWNERDRAW,
                                 20, 50 + tabHeight, 740, 400, hwnd, (HMENU)IDC_TRAFFIC_CHART,
                                 GetModuleHandle(NULL), NULL);
    
    int configX = 20;
    int configY = 50 + tabHeight;
    
    g_configControls.clear();
    
    HWND h;
    
    h = CreateWindow("STATIC", "SOCKS5 Port:", WS_CHILD | WS_VISIBLE,
                 configX + 20, configY + 20, 100, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    
    g_hwndPortEdit = CreateWindow("EDIT", "1080", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                  configX + 130, configY + 18, 100, 24, hwnd, (HMENU)IDC_PORT_EDIT,
                                  GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndPortEdit);
    
    h = CreateWindow("STATIC", "HTTP Port:", WS_CHILD | WS_VISIBLE,
                 configX + 20, configY + 55, 100, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    g_hwndHttpPortEdit = CreateWindow("EDIT", "8080", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                      configX + 130, configY + 53, 100, 24, hwnd, (HMENU)IDC_HTTP_PORT_EDIT,
                                      GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndHttpPortEdit);
    
    g_hwndAuthCheck = CreateWindow("BUTTON", "Enable Authentication", 
                                    WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                    configX + 20, configY + 90, 200, 20, hwnd, (HMENU)IDC_AUTH_CHECK,
                                    GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndAuthCheck);
    
    h = CreateWindow("STATIC", "Username:", WS_CHILD | WS_VISIBLE,
                 configX + 40, configY + 120, 80, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    g_hwndUserEdit = CreateWindow("EDIT", "admin", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                  configX + 130, configY + 118, 150, 24, hwnd, (HMENU)IDC_USER_EDIT,
                                  GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndUserEdit);
    
    h = CreateWindow("STATIC", "Password:", WS_CHILD | WS_VISIBLE,
                 configX + 40, configY + 155, 80, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    g_hwndPassEdit = CreateWindow("EDIT", "123456", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_PASSWORD,
                                  configX + 130, configY + 153, 150, 24, hwnd, (HMENU)IDC_PASS_EDIT,
                                  GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndPassEdit);
    
    g_hwndBlacklistCheck = CreateWindow("BUTTON", "Enable Blacklist", 
                                        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                        configX + 20, configY + 190, 200, 20, hwnd, (HMENU)IDC_BLACKLIST_CHECK,
                                        GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndBlacklistCheck);
    
    g_hwndWhitelistCheck = CreateWindow("BUTTON", "Enable Whitelist", 
                                        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                        configX + 20, configY + 220, 200, 20, hwnd, (HMENU)IDC_WHITELIST_CHECK,
                                        GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndWhitelistCheck);
    
    g_hwndRateLimitCheck = CreateWindow("BUTTON", "Enable Rate Limit", 
                                        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                                        configX + 20, configY + 255, 200, 20, hwnd, (HMENU)IDC_RATE_LIMIT_CHECK,
                                        GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndRateLimitCheck);
    
    h = CreateWindow("STATIC", "Upload Limit (KB/s):", WS_CHILD | WS_VISIBLE,
                 configX + 40, configY + 285, 120, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    g_hwndUploadLimit = CreateWindow("EDIT", "1024", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                     configX + 170, configY + 283, 100, 24, hwnd, (HMENU)IDC_UPLOAD_LIMIT_EDIT,
                                     GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndUploadLimit);
    
    h = CreateWindow("STATIC", "Download Limit (KB/s):", WS_CHILD | WS_VISIBLE,
                 configX + 40, configY + 320, 120, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    g_hwndDownloadLimit = CreateWindow("EDIT", "1024", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                       configX + 170, configY + 318, 100, 24, hwnd, (HMENU)IDC_DOWNLOAD_LIMIT_EDIT,
                                       GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndDownloadLimit);
    
    h = CreateWindow("STATIC", "Blacklist:", WS_CHILD | WS_VISIBLE,
                 configX + 350, configY + 20, 100, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    g_hwndBlacklistEdit = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                       configX + 350, configY + 45, 180, 24, hwnd, (HMENU)IDC_BLACKLIST_EDIT,
                                       GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndBlacklistEdit);
    h = CreateWindow("BUTTON", "Add", WS_CHILD | WS_VISIBLE,
                 configX + 540, configY + 43, 60, 28, hwnd, (HMENU)IDC_ADD_BLACKLIST,
                 GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    h = CreateWindow("BUTTON", "Remove", WS_CHILD | WS_VISIBLE,
                 configX + 610, configY + 43, 60, 28, hwnd, (HMENU)IDC_REMOVE_BLACKLIST,
                 GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    
    h = CreateWindow("STATIC", "Whitelist:", WS_CHILD | WS_VISIBLE,
                 configX + 350, configY + 85, 100, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    g_hwndWhitelistEdit = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                       configX + 350, configY + 110, 180, 24, hwnd, (HMENU)IDC_WHITELIST_EDIT,
                                       GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndWhitelistEdit);
    h = CreateWindow("BUTTON", "Add", WS_CHILD | WS_VISIBLE,
                 configX + 540, configY + 108, 60, 28, hwnd, (HMENU)IDC_ADD_WHITELIST,
                 GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    h = CreateWindow("BUTTON", "Remove", WS_CHILD | WS_VISIBLE,
                 configX + 610, configY + 108, 60, 28, hwnd, (HMENU)IDC_REMOVE_WHITELIST,
                 GetModuleHandle(NULL), NULL);
    g_configControls.push_back(h);
    
    g_hwndStartBtn = CreateWindow("BUTTON", "Start Proxy", WS_CHILD | WS_VISIBLE,
                                  configX + 350, configY + 350, 120, 35, hwnd, (HMENU)IDC_START_BUTTON,
                                  GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndStartBtn);
    g_hwndStopBtn = CreateWindow("BUTTON", "Stop Proxy", WS_CHILD | WS_VISIBLE | WS_DISABLED,
                                 configX + 490, configY + 350, 120, 35, hwnd, (HMENU)IDC_STOP_BUTTON,
                                 GetModuleHandle(NULL), NULL);
    g_configControls.push_back(g_hwndStopBtn);
    
    g_hwndLog = CreateWindow("EDIT", "", 
                             WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                             20, 50 + tabHeight, 740, 400, hwnd, (HMENU)IDC_LOG_EDIT,
                             GetModuleHandle(NULL), NULL);
    
    ShowWindow(g_hwndTraffic, SW_HIDE);
    for (HWND hCtrl : g_configControls) {
        ShowWindow(hCtrl, SW_HIDE);
    }
    ShowWindow(g_hwndLog, SW_HIDE);
    
    HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, 
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              DEFAULT_QUALITY, DEFAULT_PITCH, "Microsoft YaHei");
    SendMessage(hwnd, WM_SETFONT, (WPARAM)hFont, TRUE);
    EnumChildWindows(hwnd, [](HWND hwnd, LPARAM lParam) -> BOOL {
        SendMessage(hwnd, WM_SETFONT, (WPARAM)lParam, TRUE);
        return TRUE;
    }, (LPARAM)hFont);
}

void ProxyGUI::DrawTrafficChart(HWND hwnd, HDC hdc) {
    RECT rect;
    GetClientRect(g_hwndTraffic, &rect);
    
    FillRect(hdc, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
    
    HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(220, 220, 220));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hGridPen);
    
    for (int i = 0; i <= 5; i++) {
        int y = rect.bottom - i * (rect.bottom - rect.top) / 5;
        MoveToEx(hdc, rect.left, y, NULL);
        LineTo(hdc, rect.right, y);
    }
    
    __int64 maxSpeed = 1;
    for (size_t i = 0; i < g_uploadHistory.size(); i++) {
        if (g_uploadHistory[i] > maxSpeed) maxSpeed = g_uploadHistory[i];
        if (g_downloadHistory[i] > maxSpeed) maxSpeed = g_downloadHistory[i];
    }
    
    int chartWidth = rect.right - rect.left - 60;
    int chartHeight = rect.bottom - rect.top - 40;
    int startX = rect.left + 50;
    int startY = rect.top + 20;
    
    if (g_uploadHistory.size() > 1) {
        HPEN hUploadPen = CreatePen(PS_SOLID, 2, RGB(0, 128, 0));
        SelectObject(hdc, hUploadPen);
        
        int pointCount = (int)g_uploadHistory.size();
        for (int i = 0; i < pointCount - 1; i++) {
            int x1 = startX + i * chartWidth / (MAX_HISTORY - 1);
            int y1 = startY + chartHeight - (int)(g_uploadHistory[i] * chartHeight / maxSpeed);
            int x2 = startX + (i + 1) * chartWidth / (MAX_HISTORY - 1);
            int y2 = startY + chartHeight - (int)(g_uploadHistory[i + 1] * chartHeight / maxSpeed);
            
            MoveToEx(hdc, x1, y1, NULL);
            LineTo(hdc, x2, y2);
        }
        
        DeleteObject(hUploadPen);
    }
    
    if (g_downloadHistory.size() > 1) {
        HPEN hDownloadPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 255));
        SelectObject(hdc, hDownloadPen);
        
        int pointCount = (int)g_downloadHistory.size();
        for (int i = 0; i < pointCount - 1; i++) {
            int x1 = startX + i * chartWidth / (MAX_HISTORY - 1);
            int y1 = startY + chartHeight - (int)(g_downloadHistory[i] * chartHeight / maxSpeed);
            int x2 = startX + (i + 1) * chartWidth / (MAX_HISTORY - 1);
            int y2 = startY + chartHeight - (int)(g_downloadHistory[i + 1] * chartHeight / maxSpeed);
            
            MoveToEx(hdc, x1, y1, NULL);
            LineTo(hdc, x2, y2);
        }
        
        DeleteObject(hDownloadPen);
    }
    
    SelectObject(hdc, hOldPen);
    DeleteObject(hGridPen);
    
    char speedText[64];
    sprintf_s(speedText, "Max: %.1f KB/s", (double)maxSpeed / 1024);
    TextOut(hdc, startX, startY - 18, speedText, (int)strlen(speedText));
    
    HBRUSH hUploadBrush = CreateSolidBrush(RGB(0, 128, 0));
    HBRUSH hDownloadBrush = CreateSolidBrush(RGB(0, 0, 255));
    
    RECT legendRect = {startX, startY + chartHeight + 10, startX + 20, startY + chartHeight + 25};
    FillRect(hdc, &legendRect, hUploadBrush);
    TextOut(hdc, startX + 25, startY + chartHeight + 8, "Upload", 6);
    
    legendRect.left = startX + 100;
    legendRect.right = startX + 120;
    FillRect(hdc, &legendRect, hDownloadBrush);
    TextOut(hdc, startX + 125, startY + chartHeight + 8, "Download", 8);
    
    DeleteObject(hUploadBrush);
    DeleteObject(hDownloadBrush);
    
    __int64 uploadSpeed = TrafficManager::GetInstance().GetUploadSpeed();
    __int64 downloadSpeed = TrafficManager::GetInstance().GetDownloadSpeed();
    __int64 totalUpload = TrafficManager::GetInstance().GetTotalUpload();
    __int64 totalDownload = TrafficManager::GetInstance().GetTotalDownload();
    
    char statsText[256];
    sprintf_s(statsText, "Upload: %.2f KB/s | Download: %.2f KB/s | Total Up: %.2f MB | Total Down: %.2f MB",
              (double)uploadSpeed / 1024, (double)downloadSpeed / 1024,
              (double)totalUpload / (1024 * 1024), (double)totalDownload / (1024 * 1024));
    TextOut(hdc, startX + 250, startY + chartHeight + 8, statsText, (int)strlen(statsText));
}

void ProxyGUI::UpdateConnectionsList() {
    if (!g_hwndConnections) return;
    
    ListView_DeleteAllItems(g_hwndConnections);
    
    std::lock_guard<std::mutex> lock(g_connectionMutex);
    
    int index = 0;
    for (auto& pair : g_connections) {
        ConnectionInfo* conn = pair.second;
        
        LVITEM lvi;
        lvi.mask = LVIF_TEXT;
        lvi.iItem = index;
        lvi.iSubItem = 0;
        
        char idStr[16];
        sprintf_s(idStr, "%d", conn->id);
        lvi.pszText = idStr;
        ListView_InsertItem(g_hwndConnections, &lvi);
        
        ListView_SetItemText(g_hwndConnections, index, 1, 
                            (char*)(conn->type == PROXY_SOCKS5 ? "SOCKS5" : "HTTP"));
        ListView_SetItemText(g_hwndConnections, index, 2, conn->clientIP);
        
        char target[280];
        sprintf_s(target, "%s:%d", conn->targetHost, conn->targetPort);
        ListView_SetItemText(g_hwndConnections, index, 3, target);
        
        char uploadStr[32];
        sprintf_s(uploadStr, "%.2f KB", (double)conn->uploadBytes / 1024);
        ListView_SetItemText(g_hwndConnections, index, 4, uploadStr);
        
        char downloadStr[32];
        sprintf_s(downloadStr, "%.2f KB", (double)conn->downloadBytes / 1024);
        ListView_SetItemText(g_hwndConnections, index, 5, downloadStr);
        
        index++;
    }
}

void ProxyGUI::UpdateTrafficChart() {
    __int64 uploadSpeed = TrafficManager::GetInstance().GetUploadSpeed();
    __int64 downloadSpeed = TrafficManager::GetInstance().GetDownloadSpeed();
    
    g_uploadHistory.push_back(uploadSpeed);
    g_downloadHistory.push_back(downloadSpeed);
    
    while (g_uploadHistory.size() > MAX_HISTORY) {
        g_uploadHistory.pop_front();
    }
    while (g_downloadHistory.size() > MAX_HISTORY) {
        g_downloadHistory.pop_front();
    }
}

void ProxyGUI::AddLogMessage(const char* message) {
    if (!g_hwndLog) return;
    
    int len = GetWindowTextLength(g_hwndLog);
    SendMessage(g_hwndLog, EM_SETSEL, len, len);
    SendMessage(g_hwndLog, EM_REPLACESEL, 0, (LPARAM)message);
    SendMessage(g_hwndLog, EM_REPLACESEL, 0, (LPARAM)"\r\n");
}

void ProxyGUI::OnStart(HWND hwnd) {
    char portStr[32];
    GetWindowText(g_hwndPortEdit, portStr, sizeof(portStr));
    int socks5Port = atoi(portStr);
    
    GetWindowText(g_hwndHttpPortEdit, portStr, sizeof(portStr));
    int httpPort = atoi(portStr);
    
    char username[64], password[64];
    GetWindowText(g_hwndUserEdit, username, sizeof(username));
    GetWindowText(g_hwndPassEdit, password, sizeof(password));
    
    bool enableAuth = (SendMessage(g_hwndAuthCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);
    bool enableBlacklist = (SendMessage(g_hwndBlacklistCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);
    bool enableWhitelist = (SendMessage(g_hwndWhitelistCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);
    bool enableRateLimit = (SendMessage(g_hwndRateLimitCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);
    
    char limitStr[32];
    GetWindowText(g_hwndUploadLimit, limitStr, sizeof(limitStr));
    __int64 uploadLimit = atoi(limitStr) * 1024;
    
    GetWindowText(g_hwndDownloadLimit, limitStr, sizeof(limitStr));
    __int64 downloadLimit = atoi(limitStr) * 1024;
    
    ProxyServer::GetInstance().SetSocks5Port(socks5Port);
    ProxyServer::GetInstance().SetHttpPort(httpPort);
    
    AuthManager::GetInstance().SetCredentials(username, password);
    AuthManager::GetInstance().SetAuthEnabled(enableAuth);
    
    FilterManager::GetInstance().SetBlacklistEnabled(enableBlacklist);
    FilterManager::GetInstance().SetWhitelistEnabled(enableWhitelist);
    
    TrafficManager::GetInstance().SetMaxUploadSpeed(uploadLimit);
    TrafficManager::GetInstance().SetMaxDownloadSpeed(downloadLimit);
    TrafficManager::GetInstance().SetRateLimitEnabled(enableRateLimit);
    TrafficManager::GetInstance().ResetStats();
    
    Logger::GetInstance().Init("proxy.log");
    
    if (ProxyServer::GetInstance().Start()) {
        EnableWindow(g_hwndStartBtn, FALSE);
        EnableWindow(g_hwndStopBtn, TRUE);
        EnableWindow(g_hwndPortEdit, FALSE);
        EnableWindow(g_hwndHttpPortEdit, FALSE);
        EnableWindow(g_hwndUserEdit, FALSE);
        EnableWindow(g_hwndPassEdit, FALSE);
        EnableWindow(g_hwndAuthCheck, FALSE);
        EnableWindow(g_hwndBlacklistCheck, FALSE);
        EnableWindow(g_hwndWhitelistCheck, FALSE);
        EnableWindow(g_hwndRateLimitCheck, FALSE);
        EnableWindow(g_hwndUploadLimit, FALSE);
        EnableWindow(g_hwndDownloadLimit, FALSE);
    }
}

void ProxyGUI::OnStop(HWND hwnd) {
    ProxyServer::GetInstance().Stop();
    Logger::GetInstance().Cleanup();
    
    EnableWindow(g_hwndStartBtn, TRUE);
    EnableWindow(g_hwndStopBtn, FALSE);
    EnableWindow(g_hwndPortEdit, TRUE);
    EnableWindow(g_hwndHttpPortEdit, TRUE);
    EnableWindow(g_hwndUserEdit, TRUE);
    EnableWindow(g_hwndPassEdit, TRUE);
    EnableWindow(g_hwndAuthCheck, TRUE);
    EnableWindow(g_hwndBlacklistCheck, TRUE);
    EnableWindow(g_hwndWhitelistCheck, TRUE);
    EnableWindow(g_hwndRateLimitCheck, TRUE);
    EnableWindow(g_hwndUploadLimit, TRUE);
    EnableWindow(g_hwndDownloadLimit, TRUE);
    
    UpdateConnectionsList();
}

bool ProxyGUI::Init(HINSTANCE hInstance) {
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "ProxyServerClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    if (!RegisterClass(&wc)) {
        return false;
    }
    
    g_mainWnd = CreateWindow("ProxyServerClass", "Local Proxy Server",
                             WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
                             CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
                             NULL, NULL, hInstance, NULL);
    
    if (!g_mainWnd) {
        return false;
    }
    
    ShowWindow(g_mainWnd, SW_SHOW);
    UpdateWindow(g_mainWnd);
    
    return true;
}

HWND ProxyGUI::GetMainWindow() {
    return g_mainWnd;
}
