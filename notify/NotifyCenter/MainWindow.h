#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <memory>
#include "NotificationStore.h"
#include "NotificationHook.h"
#include "NotificationPanel.h"

struct AppConfig {
    bool startWithSystem;
    bool minimizeToTray;
    bool showNotifications;
    bool enableAggregation;
    int maxHistoryItems;
    std::wstring dataFilePath;
    COLORREF accentColor;

    AppConfig() : startWithSystem(false), minimizeToTray(true),
        showNotifications(true), enableAggregation(true),
        maxHistoryItems(10000), accentColor(RGB(0, 120, 215)) {}
};

class MainWindow {
public:
    static MainWindow& GetInstance();

    bool Create(HINSTANCE hInstance, int nCmdShow);
    void Show();
    void Hide();
    void ToggleVisibility();
    void Destroy();

    HWND GetHandle() const;
    HINSTANCE GetInstanceHandle() const;

    void RefreshNotificationList();
    void UpdateStatusBar();
    void ShowSettingsDialog();
    void ShowExportDialog();
    void ShowFilterDialog();

    AppConfig& GetConfig();
    bool LoadConfig();
    bool SaveConfig();

private:
    MainWindow();
    ~MainWindow();
    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    static LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    bool RegisterWindowClass();
    bool CreateChildWindows();
    void CreateTrayIcon();
    void RemoveTrayIcon();
    void ShowTrayMenu();
    void HandleTrayNotification(WPARAM wParam, LPARAM lParam);

    void OnCommand(HWND hWnd, WPARAM wParam, LPARAM lParam);
    void OnSize(HWND hWnd, WPARAM wParam, LPARAM lParam);
    void OnPaint(HWND hWnd);
    void OnClose(HWND hWnd);
    void OnDestroy(HWND hWnd);
    void OnNotificationCaptured(WPARAM wParam, LPARAM lParam);
    void OnHookStatusChanged(WPARAM wParam, LPARAM lParam);

    void LayoutChildWindows();
    void UpdateSearchResults();
    void ProcessCommand(int controlId);

    HWND hWnd_;
    HINSTANCE hInstance_;
    NOTIFYICONDATA nid_;
    bool trayIconCreated_;
    bool isVisible_;

    HWND hSearchEdit_;
    HWND hFilterButton_;
    HWND hExportButton_;
    HWND hSettingsButton_;
    HWND hClearButton_;
    HWND hStatusBar_;
    HWND hNotificationList_;
    HWND hSidebar_;
    HWND hAppFilterCombo_;
    HWND hAggregateCheck_;

    std::unique_ptr<NotificationPanel> notificationPanel_;
    AppConfig config_;

    static const int TOOLBAR_HEIGHT = 50;
    static const int SIDEBAR_WIDTH = 200;
    static const int STATUSBAR_HEIGHT = 24;
};
