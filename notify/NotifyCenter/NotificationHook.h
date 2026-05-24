#pragma once
#include <windows.h>
#include <string>
#include <functional>
#include <memory>

struct CapturedNotification {
    std::wstring sourceApp;
    std::wstring title;
    std::wstring message;
    std::wstring iconPath;
    DWORD processId;
    FILETIME timestamp;
};

using NotificationCallback = std::function<void(const CapturedNotification&)>;

class NotificationHook {
public:
    static NotificationHook& GetInstance();

    bool StartHook();
    void StopHook();
    bool IsHookActive() const;

    void SetNotificationCallback(NotificationCallback callback);

    HWND GetNotifyWindow() const;

private:
    NotificationHook();
    ~NotificationHook();
    NotificationHook(const NotificationHook&) = delete;
    NotificationHook& operator=(const NotificationHook&) = delete;

    static LRESULT CALLBACK ShellProc(int code, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK CallWndProc(int code, WPARAM wParam, LPARAM lParam);
    static DWORD WINAPI MonitorThread(LPVOID param);

    bool InitializeUIAutomation();
    void CleanupUIAutomation();

    void ProcessNotification(const CapturedNotification& notification);

    HHOOK shellHook_;
    HHOOK callWndHook_;
    HANDLE monitorThread_;
    HANDLE stopEvent_;
    bool isActive_;
    NotificationCallback callback_;
    HWND notifyWindow_;

    struct Impl;
    std::unique_ptr<Impl> impl_;
};
