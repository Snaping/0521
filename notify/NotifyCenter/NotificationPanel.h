#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <memory>
#include "NotificationStore.h"

struct NotificationCard {
    std::wstring id;
    std::wstring appName;
    std::wstring title;
    std::wstring message;
    std::wstring timeString;
    HICON hIcon;
    bool isRead;
    bool isAggregated;
    int groupCount;
    RECT rect;
};

class NotificationPanel {
public:
    NotificationPanel();
    ~NotificationPanel();

    bool Create(HWND hParent, HINSTANCE hInstance);
    void Destroy();

    void SetNotifications(const std::vector<NotificationItem>& items);
    void AddNotification(const NotificationItem& item);
    void RemoveNotification(const std::wstring& id);
    void UpdateNotification(const NotificationItem& item);
    void ClearAll();

    void Refresh();
    void ScrollToTop();
    void ScrollToBottom();

    HWND GetHandle() const;

    void SetAccentColor(COLORREF color);
    void SetAggregationEnabled(bool enabled);
    void SetHoveredCardIndex(int index);
    int GetHoveredCardIndex() const;

private:
    static LRESULT CALLBACK PanelProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    void OnPaint(HWND hWnd);
    void OnSize(HWND hWnd, WPARAM wParam, LPARAM lParam);
    void OnMouseMove(HWND hWnd, WPARAM wParam, LPARAM lParam);
    void OnLButtonDown(HWND hWnd, WPARAM wParam, LPARAM lParam);
    void OnLButtonUp(HWND hWnd, WPARAM wParam, LPARAM lParam);
    void OnMouseLeave(HWND hWnd);

    void DrawCard(HDC hdc, const NotificationCard& card, int yPos);
    void DrawBackground(HDC hdc);
    void CalculateLayout();
    int HitTest(int x, int y);

    std::wstring FormatTimeString(const FILETIME& ft);

    HWND hWnd_;
    HWND hParent_;
    HINSTANCE hInstance_;

    std::vector<NotificationCard> cards_;
    std::vector<NotificationItem> notifications_;
    int scrollPos_;
    int totalHeight_;
    int hoveredIndex_;
    bool aggregationEnabled_;
    COLORREF accentColor_;
    HBRUSH backgroundBrush_;

    static const int CARD_MARGIN = 8;
    static const int CARD_PADDING = 12;
    static const int CARD_HEIGHT = 80;
    static const int CARD_ICON_SIZE = 32;
    static const int SCROLL_STEP = 20;
};
