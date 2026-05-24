#include "MainWindow.h"
#include "resource.h"
#include "SettingsDialog.h"
#include "SearchEngine.h"
#include "ExportManager.h"
#include <commctrl.h>
#include <shlwapi.h>
#include <sstream>
#include <fstream>
#include <windowsx.h>

#pragma comment(lib, "Comctl32.lib")

static const int TIMER_HOOK_CHECK = 1;
constexpr int TOOLBAR_BTN_SEARCH = 1001;
constexpr int TOOLBAR_BTN_EXPORT = 1002;
constexpr int TOOLBAR_BTN_SETTINGS = 1003;
constexpr int TOOLBAR_BTN_CLEAR = 1004;

MainWindow::MainWindow()
    : hWnd_(nullptr)
    , hInstance_(nullptr)
    , trayIconCreated_(false)
    , isVisible_(false)
    , hSearchEdit_(nullptr)
    , hFilterButton_(nullptr)
    , hExportButton_(nullptr)
    , hSettingsButton_(nullptr)
    , hClearButton_(nullptr)
    , hStatusBar_(nullptr)
    , hNotificationList_(nullptr)
    , hSidebar_(nullptr)
    , hAppFilterCombo_(nullptr)
    , hAggregateCheck_(nullptr)
{
}

MainWindow::~MainWindow() {
    Destroy();
}

MainWindow& MainWindow::GetInstance() {
    static MainWindow instance;
    return instance;
}

bool MainWindow::RegisterWindowClass() {
    WNDCLASSEX wcex = {};
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WindowProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance_;
    wcex.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = nullptr;
    wcex.lpszClassName = APP_CLASS_NAME;
    wcex.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);

    return RegisterClassEx(&wcex) != 0;
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    MainWindow* self = nullptr;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        self = static_cast<MainWindow*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hWnd_ = hWnd;
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    }

    if (self) {
        return self->HandleMessage(hWnd, uMsg, wParam, lParam);
    }

    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE:
        if (CreateChildWindows()) {
            CreateTrayIcon();
            LoadConfig();
            SetTimer(hWnd, TIMER_HOOK_CHECK, 1000, nullptr);
            RefreshNotificationList();
            UpdateStatusBar();
        }
        return 0;

    case WM_COMMAND:
        OnCommand(hWnd, wParam, lParam);
        return 0;

    case WM_SIZE:
        OnSize(hWnd, wParam, lParam);
        return 0;

    case WM_PAINT:
        OnPaint(hWnd);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_CLOSE:
        OnClose(hWnd);
        return 0;

    case WM_DESTROY:
        OnDestroy(hWnd);
        return 0;

    case WM_NOTIFICATION_CAPTURED:
        OnNotificationCaptured(wParam, lParam);
        return 0;

    case WM_HOOK_STATUS_CHANGED:
        OnHookStatusChanged(wParam, lParam);
        return 0;

    case WM_TIMER:
        RefreshNotificationList();
        UpdateStatusBar();
        return 0;

    case WM_APP + 1:
        if (lParam == WM_LBUTTONDBLCLK) {
            ToggleVisibility();
        } else if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
            ShowTrayMenu();
        } else if (lParam == WM_LBUTTONUP) {
            Show();
        }
        return 0;

    default:
        return DefWindowProc(hWnd, uMsg, wParam, lParam);
    }
}

bool MainWindow::Create(HINSTANCE hInstance, int nCmdShow) {
    hInstance_ = hInstance;

    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES | ICC_BAR_CLASSES;
    InitCommonControlsEx(&icc);

    if (!RegisterWindowClass()) {
        return false;
    }

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int windowWidth = 900;
    int windowHeight = 650;
    int x = (screenWidth - windowWidth) / 2;
    int y = (screenHeight - windowHeight) / 2;

    hWnd_ = CreateWindowEx(
        0,
        APP_CLASS_NAME,
        APP_TITLE,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        x, y, windowWidth, windowHeight,
        nullptr,
        nullptr,
        hInstance_,
        this
    );

    if (!hWnd_) {
        return false;
    }

    ShowWindow(hWnd_, nCmdShow);
    UpdateWindow(hWnd_);

    isVisible_ = true;

    NotificationHook::GetInstance().SetNotificationCallback(
        [this](const CapturedNotification& notification) {
            NotificationItem item;
            item.sourceApp = notification.sourceApp;
            item.title = notification.title;
            item.message = notification.message;
            item.iconPath = notification.iconPath;
            item.type = NotificationType::Info;
            item.priority = NotificationPriority::Normal;

            if (FilterRuleManager::GetInstance().ShouldProcessNotification(item)) {
                NotificationItem filteredItem = FilterRuleManager::GetInstance().ApplyFilters(item);
                NotificationStore::GetInstance().AddNotification(filteredItem);

                if (hWnd_) {
                    PostMessage(hWnd_, WM_NOTIFICATION_CAPTURED, 0, 0);
                }
            }
        }
    );

    NotificationHook::GetInstance().StartHook();

    if (NotificationStore::GetInstance().GetTotalCount() == 0) {
        NotificationItem demo1;
        demo1.sourceApp = L"System";
        demo1.title = L"Windows Update";
        demo1.message = L"Your device is up to date. No updates are available.";
        demo1.type = NotificationType::Info;
        demo1.priority = NotificationPriority::Normal;
        NotificationStore::GetInstance().AddNotification(demo1);

        NotificationItem demo2;
        demo2.sourceApp = L"Microsoft Edge";
        demo2.title = L"New Message";
        demo2.message = L"You have 3 unread messages in your inbox.";
        demo2.type = NotificationType::Info;
        demo2.priority = NotificationPriority::Normal;
        NotificationStore::GetInstance().AddNotification(demo2);

        NotificationItem demo3;
        demo3.sourceApp = L"Security Center";
        demo3.title = L"Virus Protection";
        demo3.message = L"Last scan completed: 2 hours ago. No threats found.";
        demo3.type = NotificationType::Success;
        demo3.priority = NotificationPriority::Normal;
        NotificationStore::GetInstance().AddNotification(demo3);

        NotificationItem demo4;
        demo4.sourceApp = L"System";
        demo4.title = L"Low Disk Space";
        demo4.message = L"You are running low on disk space on drive C:. Free up some space.";
        demo4.type = NotificationType::Warning;
        demo4.priority = NotificationPriority::High;
        NotificationStore::GetInstance().AddNotification(demo4);

        NotificationItem demo5;
        demo5.sourceApp = L"Microsoft Edge";
        demo5.title = L"New Message";
        demo5.message = L"Meeting reminder: Project review at 3 PM.";
        demo5.type = NotificationType::Info;
        demo5.priority = NotificationPriority::Normal;
        NotificationStore::GetInstance().AddNotification(demo5);
    }

    RefreshNotificationList();
    UpdateStatusBar();

    return true;
}

void MainWindow::Show() {
    if (hWnd_) {
        ShowWindow(hWnd_, SW_SHOW);
        SetForegroundWindow(hWnd_);
        isVisible_ = true;
    }
}

void MainWindow::Hide() {
    if (hWnd_) {
        ShowWindow(hWnd_, SW_HIDE);
        isVisible_ = false;
    }
}

void MainWindow::ToggleVisibility() {
    if (isVisible_) {
        Hide();
    } else {
        Show();
    }
}

void MainWindow::Destroy() {
    if (hWnd_) {
        DestroyWindow(hWnd_);
        hWnd_ = nullptr;
    }

    NotificationHook::GetInstance().StopHook();
}

HWND MainWindow::GetHandle() const {
    return hWnd_;
}

HINSTANCE MainWindow::GetInstanceHandle() const {
    return hInstance_;
}

void MainWindow::OnCommand(HWND hWnd, WPARAM wParam, LPARAM lParam) {
    int controlId = LOWORD(wParam);
    int notificationCode = HIWORD(wParam);

    switch (controlId) {
    case TOOLBAR_BTN_SEARCH:
        UpdateSearchResults();
        break;

    case TOOLBAR_BTN_EXPORT:
        ShowExportDialog();
        break;

    case TOOLBAR_BTN_SETTINGS:
        ShowSettingsDialog();
        break;

    case TOOLBAR_BTN_CLEAR:
        NotificationStore::GetInstance().ClearAll();
        RefreshNotificationList();
        UpdateStatusBar();
        break;

    case IDC_SEARCH_BUTTON:
        if (notificationCode == BN_CLICKED || notificationCode == EN_CHANGE) {
            UpdateSearchResults();
        }
        break;

    case IDOK:
        if (lParam != 0 && GetDlgCtrlID((HWND)lParam) == IDC_SEARCH_EDIT) {
            UpdateSearchResults();
        }
        break;

    case IDC_CLEAR_BUTTON:
        if (notificationCode == BN_CLICKED) {
            NotificationStore::GetInstance().ClearAll();
            RefreshNotificationList();
            UpdateStatusBar();
        }
        break;

    case IDC_EXPORT_BUTTON:
        if (notificationCode == BN_CLICKED) {
            ShowExportDialog();
        }
        break;

    case IDC_SETTINGS_BUTTON:
        if (notificationCode == BN_CLICKED) {
            ShowSettingsDialog();
        }
        break;

    case IDM_TRAY_SHOW:
        Show();
        break;

    case IDM_TRAY_SETTINGS:
        ShowSettingsDialog();
        break;

    case IDM_TRAY_EXIT:
    case IDM_FILE_EXIT:
        Destroy();
        PostQuitMessage(0);
        break;

    case IDM_FILE_EXPORT:
        ShowExportDialog();
        break;

    case IDM_FILE_CLEAR:
        NotificationStore::GetInstance().ClearAll();
        RefreshNotificationList();
        UpdateStatusBar();
        break;

    case IDC_AGGREGATE_CHECK:
        if (notificationCode == BN_CLICKED) {
            config_.enableAggregation = (SendMessage(hAggregateCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED);
            RefreshNotificationList();
        }
        break;

    case IDC_APP_FILTER_COMBO:
        if (notificationCode == CBN_SELCHANGE) {
            UpdateSearchResults();
        }
        break;

    case IDM_HELP_ABOUT:
        MessageBox(hWnd,
            L"Notification Enhancement Center\nVersion 1.0\n\nEnhanced tray notification management system",
            L"About", MB_OK | MB_ICONINFORMATION);
        break;
    }
}

void MainWindow::OnSize(HWND hWnd, WPARAM wParam, LPARAM lParam) {
    if (wParam == SIZE_MINIMIZED && config_.minimizeToTray) {
        Hide();
        return;
    }

    LayoutChildWindows();
}

void MainWindow::OnPaint(HWND hWnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    RECT rect;
    GetClientRect(hWnd, &rect);

    HBRUSH hBrush = CreateSolidBrush(RGB(245, 245, 245));
    FillRect(hdc, &rect, hBrush);
    DeleteObject(hBrush);

    EndPaint(hWnd, &ps);
}

void MainWindow::OnClose(HWND hWnd) {
    if (config_.minimizeToTray) {
        Hide();
    } else {
        Destroy();
        PostQuitMessage(0);
    }
}

void MainWindow::OnDestroy(HWND hWnd) {
    SaveConfig();
    RemoveTrayIcon();
    KillTimer(hWnd, TIMER_HOOK_CHECK);
}

void MainWindow::OnNotificationCaptured(WPARAM wParam, LPARAM lParam) {
    RefreshNotificationList();
    UpdateStatusBar();
}

void MainWindow::OnHookStatusChanged(WPARAM wParam, LPARAM lParam) {
    UpdateStatusBar();
}

void MainWindow::RefreshNotificationList() {
    if (!notificationPanel_) {
        return;
    }

    std::vector<NotificationItem> items;

    if (config_.enableAggregation) {
        items = NotificationStore::GetInstance().GetAggregatedNotifications();
    } else {
        items = NotificationStore::GetInstance().GetAllNotifications();
    }

    if (hAppFilterCombo_ && IsWindow(hAppFilterCombo_)) {
        int sel = ComboBox_GetCurSel(hAppFilterCombo_);
        if (sel > 0) {
            wchar_t appName[256] = {};
            ComboBox_GetLBText(hAppFilterCombo_, sel, appName);
            if (wcslen(appName) > 0 && wcscmp(appName, L"All Applications") != 0) {
                std::vector<NotificationItem> filtered;
                for (const auto& item : items) {
                    if (_wcsicmp(item.sourceApp.c_str(), appName) == 0) {
                        filtered.push_back(item);
                    }
                }
                items = filtered;
            }
        }
    }

    if (hSearchEdit_ && IsWindow(hSearchEdit_)) {
        wchar_t keyword[256] = {};
        GetWindowText(hSearchEdit_, keyword, 256);
        if (wcslen(keyword) > 0) {
            std::vector<NotificationItem> filtered;
            for (const auto& item : items) {
                std::wstring upperTitle = item.title;
                std::wstring upperMessage = item.message;
                std::wstring upperKeyword = keyword;

                CharUpperBuff(upperTitle.data(), static_cast<DWORD>(upperTitle.length()));
                CharUpperBuff(upperMessage.data(), static_cast<DWORD>(upperMessage.length()));
                CharUpperBuff(upperKeyword.data(), static_cast<DWORD>(upperKeyword.length()));

                if (upperTitle.find(upperKeyword) != std::wstring::npos ||
                    upperMessage.find(upperKeyword) != std::wstring::npos ||
                    _wcsicmp(item.sourceApp.c_str(), keyword) == 0) {
                    filtered.push_back(item);
                }
            }
            items = filtered;
        }
    }

    notificationPanel_->SetNotifications(items);
    notificationPanel_->SetAggregationEnabled(config_.enableAggregation);
    notificationPanel_->Refresh();
}

void MainWindow::UpdateStatusBar() {
    if (!hStatusBar_ || !IsWindow(hStatusBar_)) {
        return;
    }

    std::wstring status;
    size_t total = NotificationStore::GetInstance().GetTotalCount();
    size_t unread = NotificationStore::GetInstance().GetUnreadCount();

    status = L"Total: " + std::to_wstring(total) + L" notifications | Unread: " + std::to_wstring(unread);

    if (NotificationHook::GetInstance().IsHookActive()) {
        status += L" | Monitoring: Active";
    } else {
        status += L" | Monitoring: Inactive";
    }

    if (config_.enableAggregation) {
        status += L" | Aggregation: On";
    }

    SetWindowText(hStatusBar_, status.c_str());
}

void MainWindow::ShowSettingsDialog() {
    static SettingsDialog settingsDialog;
    settingsDialog.Show(hWnd_, hInstance_);
}

void MainWindow::ShowExportDialog() {
    OPENFILENAME ofn = {};
    wchar_t fileName[MAX_PATH] = L"notifications.json";
    wchar_t filter[] = L"JSON Files (*.json)\0*.json\0CSV Files (*.csv)\0*.csv\0XML Files (*.xml)\0*.xml\0HTML Files (*.html)\0*.html\0All Files (*.*)\0*.*\0";

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd_;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = filter;
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"json";

    if (GetSaveFileName(&ofn)) {
        ExportOptions options;
        switch (ofn.nFilterIndex) {
        case 1: options.format = ExportFormat::JSON; break;
        case 2: options.format = ExportFormat::CSV; break;
        case 3: options.format = ExportFormat::XML; break;
        case 4: options.format = ExportFormat::HTML; break;
        default: options.format = ExportFormat::JSON; break;
        }

        if (ExportManager::GetInstance().ExportNotifications(fileName, options)) {
            MessageBox(hWnd_, L"Export completed successfully!", L"Export", MB_OK | MB_ICONINFORMATION);
        } else {
            MessageBox(hWnd_, L"Export failed. Please check file permissions.", L"Export Error", MB_OK | MB_ICONERROR);
        }
    }
}

void MainWindow::ShowFilterDialog() {
    ShowSettingsDialog();
}

AppConfig& MainWindow::GetConfig() {
    return config_;
}

bool MainWindow::LoadConfig() {
    wchar_t configPath[MAX_PATH] = {};
    GetModuleFileName(nullptr, configPath, MAX_PATH);
    PathRemoveFileSpec(configPath);
    wcscat_s(configPath, MAX_PATH, L"\\config.dat");

    std::wifstream file(configPath);
    if (!file.is_open()) {
        return false;
    }

    std::wstring line;
    while (std::getline(file, line)) {
        size_t eqPos = line.find(L'=');
        if (eqPos != std::wstring::npos) {
            std::wstring key = line.substr(0, eqPos);
            std::wstring value = line.substr(eqPos + 1);

            if (key == L"startWithSystem") {
                config_.startWithSystem = (value == L"1");
            } else if (key == L"minimizeToTray") {
                config_.minimizeToTray = (value == L"1");
            } else if (key == L"showNotifications") {
                config_.showNotifications = (value == L"1");
            } else if (key == L"enableAggregation") {
                config_.enableAggregation = (value == L"1");
            } else if (key == L"maxHistoryItems") {
                config_.maxHistoryItems = std::stoi(value);
            }
        }
    }

    file.close();

    wchar_t dataPath[MAX_PATH] = {};
    GetModuleFileName(nullptr, dataPath, MAX_PATH);
    PathRemoveFileSpec(dataPath);
    wcscat_s(dataPath, MAX_PATH, L"\\notifications.dat");
    config_.dataFilePath = dataPath;

    NotificationStore::GetInstance().LoadFromFile(config_.dataFilePath);

    wchar_t rulesPath[MAX_PATH] = {};
    GetModuleFileName(nullptr, rulesPath, MAX_PATH);
    PathRemoveFileSpec(rulesPath);
    wcscat_s(rulesPath, MAX_PATH, L"\\rules.dat");
    FilterRuleManager::GetInstance().LoadRules(rulesPath);

    return true;
}

bool MainWindow::SaveConfig() {
    wchar_t configPath[MAX_PATH] = {};
    GetModuleFileName(nullptr, configPath, MAX_PATH);
    PathRemoveFileSpec(configPath);
    wcscat_s(configPath, MAX_PATH, L"\\config.dat");

    std::wofstream file(configPath);
    if (!file.is_open()) {
        return false;
    }

    file << L"startWithSystem=" << (config_.startWithSystem ? L"1" : L"0") << std::endl;
    file << L"minimizeToTray=" << (config_.minimizeToTray ? L"1" : L"0") << std::endl;
    file << L"showNotifications=" << (config_.showNotifications ? L"1" : L"0") << std::endl;
    file << L"enableAggregation=" << (config_.enableAggregation ? L"1" : L"0") << std::endl;
    file << L"maxHistoryItems=" << config_.maxHistoryItems << std::endl;

    file.close();

    NotificationStore::GetInstance().SaveToFile(config_.dataFilePath);

    wchar_t rulesPath[MAX_PATH] = {};
    GetModuleFileName(nullptr, rulesPath, MAX_PATH);
    PathRemoveFileSpec(rulesPath);
    wcscat_s(rulesPath, MAX_PATH, L"\\rules.dat");
    FilterRuleManager::GetInstance().SaveRules(rulesPath);

    return true;
}

bool MainWindow::CreateChildWindows() {
    RECT clientRect;
    GetClientRect(hWnd_, &clientRect);

    int toolbarHeight = 50;
    int statusbarHeight = 24;
    int sidebarWidth = 200;

    HWND hToolbarBg = CreateWindowEx(
        0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_WHITERECT,
        0, 0, clientRect.right, toolbarHeight,
        hWnd_, nullptr, hInstance_, nullptr
    );

    hSearchEdit_ = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_BORDER,
        10, 13, 250, 24,
        hWnd_, (HMENU)IDC_SEARCH_EDIT, hInstance_, nullptr
    );

    HFONT hSearchFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    SendMessage(hSearchEdit_, WM_SETFONT, (WPARAM)hSearchFont, TRUE);
    SendMessage(hSearchEdit_, EM_SETCUEBANNER, 0, (LPARAM)L"Search notifications...");

    int buttonY = 13;
    int buttonWidth = 80;
    int buttonHeight = 24;
    int buttonGap = 10;
    int startX = clientRect.right - (buttonWidth * 4 + buttonGap * 3) - 10;

    hExportButton_ = CreateWindowEx(
        0, L"BUTTON", L"Export",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        startX, buttonY, buttonWidth, buttonHeight,
        hWnd_, reinterpret_cast<HMENU>(TOOLBAR_BTN_EXPORT), hInstance_, nullptr
    );

    hSettingsButton_ = CreateWindowEx(
        0, L"BUTTON", L"Settings",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        startX + buttonWidth + buttonGap, buttonY, buttonWidth, buttonHeight,
        hWnd_, reinterpret_cast<HMENU>(TOOLBAR_BTN_SETTINGS), hInstance_, nullptr
    );

    hClearButton_ = CreateWindowEx(
        0, L"BUTTON", L"Clear All",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        startX + (buttonWidth + buttonGap) * 2, buttonY, buttonWidth, buttonHeight,
        hWnd_, reinterpret_cast<HMENU>(TOOLBAR_BTN_CLEAR), hInstance_, nullptr
    );

    hFilterButton_ = CreateWindowEx(
        0, L"BUTTON", L"Filters",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        startX + (buttonWidth + buttonGap) * 3, buttonY, buttonWidth, buttonHeight,
        hWnd_, reinterpret_cast<HMENU>(TOOLBAR_BTN_SEARCH), hInstance_, nullptr
    );

    HFONT hButtonFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    SendMessage(hExportButton_, WM_SETFONT, (WPARAM)hButtonFont, TRUE);
    SendMessage(hSettingsButton_, WM_SETFONT, (WPARAM)hButtonFont, TRUE);
    SendMessage(hClearButton_, WM_SETFONT, (WPARAM)hButtonFont, TRUE);
    SendMessage(hFilterButton_, WM_SETFONT, (WPARAM)hButtonFont, TRUE);

    hSidebar_ = CreateWindowEx(
        0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_WHITERECT,
        0, toolbarHeight, sidebarWidth,
        clientRect.bottom - toolbarHeight - statusbarHeight,
        hWnd_, nullptr, hInstance_, nullptr
    );

    if (hSidebar_) {
        HWND hSidebarTitle = CreateWindowEx(
            0, L"STATIC", L"Filters",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            10, 10, 180, 20,
            hSidebar_, nullptr, hInstance_, nullptr
        );

        HFONT hFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        SendMessage(hSidebarTitle, WM_SETFONT, (WPARAM)hFont, TRUE);

        HWND hAppLabel = CreateWindowEx(
            0, L"STATIC", L"Application:",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            10, 45, 180, 16,
            hSidebar_, nullptr, hInstance_, nullptr
        );

        hAppFilterCombo_ = CreateWindowEx(
            0, L"COMBOBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST | WS_BORDER,
            10, 62, 180, 200,
            hSidebar_, (HMENU)IDC_APP_FILTER_COMBO, hInstance_, nullptr
        );

        if (hAppFilterCombo_) {
            SendMessage(hAppFilterCombo_, CB_ADDSTRING, 0, (LPARAM)L"All Applications");
            SendMessage(hAppFilterCombo_, CB_SETCURSEL, 0, 0);

            auto apps = NotificationStore::GetInstance().GetAllAppNames();
            for (const auto& app : apps) {
                SendMessage(hAppFilterCombo_, CB_ADDSTRING, 0, (LPARAM)app.c_str());
            }
        }

        hAggregateCheck_ = CreateWindowEx(
            0, L"BUTTON", L"Enable Aggregation",
            WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
            10, 100, 180, 20,
            hSidebar_, (HMENU)IDC_AGGREGATE_CHECK, hInstance_, nullptr
        );

        if (config_.enableAggregation && hAggregateCheck_) {
            SendMessage(hAggregateCheck_, BM_SETCHECK, BST_CHECKED, 0);
        }
    }

    notificationPanel_ = std::make_unique<NotificationPanel>();
    notificationPanel_->Create(hWnd_, hInstance_);

    hStatusBar_ = CreateWindowEx(
        0, STATUSCLASSNAME, nullptr,
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0,
        hWnd_, nullptr, hInstance_, nullptr
    );

    if (hStatusBar_) {
        int parts[2] = { 450, -1 };
        SendMessage(hStatusBar_, SB_SETPARTS, 2, (LPARAM)parts);
        MoveWindow(hStatusBar_, 0, clientRect.bottom - statusbarHeight,
            clientRect.right, statusbarHeight, TRUE);
    }

    LayoutChildWindows();

    return true;
}

void MainWindow::LayoutChildWindows() {
    if (!hWnd_) {
        return;
    }

    RECT clientRect;
    GetClientRect(hWnd_, &clientRect);

    int toolbarHeight = 50;
    int statusbarHeight = 24;
    int sidebarWidth = 200;

    if (hSearchEdit_ && IsWindow(hSearchEdit_)) {
        MoveWindow(hSearchEdit_, 10, 13, 250, 24, TRUE);
    }

    int buttonY = 13;
    int buttonWidth = 80;
    int buttonHeight = 24;
    int buttonGap = 10;
    int startX = clientRect.right - (buttonWidth * 4 + buttonGap * 3) - 10;

    if (hExportButton_ && IsWindow(hExportButton_)) {
        MoveWindow(hExportButton_, startX, buttonY, buttonWidth, buttonHeight, TRUE);
    }

    if (hSettingsButton_ && IsWindow(hSettingsButton_)) {
        MoveWindow(hSettingsButton_, startX + buttonWidth + buttonGap, buttonY, buttonWidth, buttonHeight, TRUE);
    }

    if (hClearButton_ && IsWindow(hClearButton_)) {
        MoveWindow(hClearButton_, startX + (buttonWidth + buttonGap) * 2, buttonY, buttonWidth, buttonHeight, TRUE);
    }

    if (hFilterButton_ && IsWindow(hFilterButton_)) {
        MoveWindow(hFilterButton_, startX + (buttonWidth + buttonGap) * 3, buttonY, buttonWidth, buttonHeight, TRUE);
    }

    if (hSidebar_ && IsWindow(hSidebar_)) {
        MoveWindow(hSidebar_, 0, toolbarHeight, sidebarWidth,
            clientRect.bottom - toolbarHeight - statusbarHeight, TRUE);
    }

    if (notificationPanel_ && notificationPanel_->GetHandle()) {
        int panelX = sidebarWidth;
        int panelY = toolbarHeight;
        int panelW = clientRect.right - sidebarWidth;
        int panelH = clientRect.bottom - toolbarHeight - statusbarHeight;

        MoveWindow(notificationPanel_->GetHandle(), panelX, panelY, panelW, panelH, TRUE);
        notificationPanel_->Refresh();
    }

    if (hStatusBar_ && IsWindow(hStatusBar_)) {
        MoveWindow(hStatusBar_, 0, clientRect.bottom - statusbarHeight,
            clientRect.right, statusbarHeight, TRUE);
    }
}

void MainWindow::CreateTrayIcon() {
    nid_ = {};
    nid_.cbSize = sizeof(NOTIFYICONDATA);
    nid_.hWnd = hWnd_;
    nid_.uID = 1;
    nid_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid_.uCallbackMessage = WM_APP + 1;
    nid_.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcscpy_s(nid_.szTip, APP_TITLE);

    trayIconCreated_ = Shell_NotifyIcon(NIM_ADD, &nid_) != 0;
}

void MainWindow::RemoveTrayIcon() {
    if (trayIconCreated_) {
        Shell_NotifyIcon(NIM_DELETE, &nid_);
        trayIconCreated_ = false;
    }
}

void MainWindow::ShowTrayMenu() {
    POINT pt;
    GetCursorPos(&pt);

    HMENU hMenu = CreatePopupMenu();
    AppendMenu(hMenu, MF_STRING, IDM_TRAY_SHOW, L"Show Notification Center");
    AppendMenu(hMenu, MF_STRING, IDM_TRAY_SETTINGS, L"Settings");
    AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenu(hMenu, MF_STRING, IDM_TRAY_EXIT, L"Exit");

    SetForegroundWindow(hWnd_);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd_, nullptr);
    DestroyMenu(hMenu);
}

void MainWindow::HandleTrayNotification(WPARAM wParam, LPARAM lParam) {
    if (wParam != 1) {
        return;
    }

    switch (lParam) {
    case WM_LBUTTONDBLCLK:
        ToggleVisibility();
        break;
    case WM_RBUTTONUP:
        ShowTrayMenu();
        break;
    case WM_LBUTTONUP:
        Show();
        break;
    }
}

void MainWindow::UpdateSearchResults() {
    RefreshNotificationList();
}

void MainWindow::ProcessCommand(int controlId) {
}
