#include "NotificationHook.h"
#include <uiautomation.h>
#include <algorithm>
#include <psapi.h>

#pragma comment(lib, "Uiautomationcore.lib")

struct NotificationHook::Impl {
    IUIAutomation* pUIAutomation;
    IUIAutomationElement* pRootElement;
    HWINEVENTHOOK hWinEventHook;

    Impl() : pUIAutomation(nullptr), pRootElement(nullptr), hWinEventHook(nullptr) {}
};

NotificationHook::NotificationHook()
    : shellHook_(nullptr)
    , callWndHook_(nullptr)
    , monitorThread_(nullptr)
    , stopEvent_(nullptr)
    , isActive_(false)
    , notifyWindow_(nullptr)
    , impl_(std::make_unique<Impl>())
{
}

NotificationHook::~NotificationHook() {
    StopHook();
    CleanupUIAutomation();
}

NotificationHook& NotificationHook::GetInstance() {
    static NotificationHook instance;
    return instance;
}

bool NotificationHook::InitializeUIAutomation() {
    HRESULT hr = CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&impl_->pUIAutomation));

    if (SUCCEEDED(hr) && impl_->pUIAutomation) {
        hr = impl_->pUIAutomation->GetRootElement(&impl_->pRootElement);
        if (SUCCEEDED(hr)) {
            return true;
        }
    }

    CleanupUIAutomation();
    return false;
}

void NotificationHook::CleanupUIAutomation() {
    if (impl_->pRootElement) {
        impl_->pRootElement->Release();
        impl_->pRootElement = nullptr;
    }
    if (impl_->pUIAutomation) {
        impl_->pUIAutomation->Release();
        impl_->pUIAutomation = nullptr;
    }
}

LRESULT CALLBACK NotificationHook::ShellProc(int code, WPARAM wParam, LPARAM lParam) {
    if (code == HSHELL_WINDOWCREATED) {
        HWND hWnd = reinterpret_cast<HWND>(wParam);
        wchar_t className[256] = {};
        GetClassName(hWnd, className, 256);

        if (_wcsicmp(className, L"Windows.UI.Core.CoreWindow") == 0 ||
            _wcsicmp(className, L"Shell_TrayWnd") == 0 ||
            _wcsicmp(className, L"Shell_SecondaryTrayWnd") == 0) {
        }
    }

    return CallNextHookEx(nullptr, code, wParam, lParam);
}

LRESULT CALLBACK NotificationHook::CallWndProc(int code, WPARAM wParam, LPARAM lParam) {
    if (code >= 0) {
        CWPSTRUCT* msg = reinterpret_cast<CWPSTRUCT*>(lParam);
        if (msg->message == WM_NOTIFY || msg->message == NIN_SELECT || msg->message == NIN_POPUPOPEN) {
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

DWORD WINAPI NotificationHook::MonitorThread(LPVOID param) {
    NotificationHook* self = static_cast<NotificationHook*>(param);

    self->notifyWindow_ = FindWindow(L"Shell_TrayWnd", nullptr);
    if (!self->notifyWindow_) {
        self->notifyWindow_ = FindWindow(L"NotifyIconOverflowWindow", nullptr);
    }

    HWINEVENTHOOK hEventHook = SetWinEventHook(
        EVENT_OBJECT_SHOW,
        EVENT_OBJECT_STATECHANGE,
        nullptr,
        nullptr,
        0,
        0,
        WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS
    );

    if (!hEventHook) {
        return 1;
    }

    self->impl_->hWinEventHook = hEventHook;

    while (WaitForSingleObject(self->stopEvent_, 500) == WAIT_TIMEOUT) {
        if (!self->isActive_) {
            break;
        }
    }

    if (hEventHook) {
        UnhookWinEvent(hEventHook);
    }

    return 0;
}

bool NotificationHook::StartHook() {
    if (isActive_) {
        return true;
    }

    CoInitialize(nullptr);

    if (!InitializeUIAutomation()) {
    }

    stopEvent_ = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!stopEvent_) {
        return false;
    }

    isActive_ = true;

    monitorThread_ = CreateThread(nullptr, 0, MonitorThread, this, 0, nullptr);
    if (!monitorThread_) {
        isActive_ = false;
        CloseHandle(stopEvent_);
        stopEvent_ = nullptr;
        return false;
    }

    return true;
}

void NotificationHook::StopHook() {
    if (!isActive_) {
        return;
    }

    isActive_ = false;

    if (stopEvent_) {
        SetEvent(stopEvent_);
    }

    if (monitorThread_) {
        WaitForSingleObject(monitorThread_, 2000);
        CloseHandle(monitorThread_);
        monitorThread_ = nullptr;
    }

    if (stopEvent_) {
        CloseHandle(stopEvent_);
        stopEvent_ = nullptr;
    }

    if (shellHook_) {
        UnhookWindowsHookEx(shellHook_);
        shellHook_ = nullptr;
    }

    if (callWndHook_) {
        UnhookWindowsHookEx(callWndHook_);
        callWndHook_ = nullptr;
    }

    CleanupUIAutomation();
}

bool NotificationHook::IsHookActive() const {
    return isActive_;
}

void NotificationHook::SetNotificationCallback(NotificationCallback callback) {
    callback_ = std::move(callback);
}

HWND NotificationHook::GetNotifyWindow() const {
    return notifyWindow_;
}

void NotificationHook::ProcessNotification(const CapturedNotification& notification) {
    if (callback_) {
        callback_(notification);
    }
}
