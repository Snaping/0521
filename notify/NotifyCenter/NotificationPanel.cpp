#include "NotificationPanel.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

static const wchar_t* PANEL_CLASS_NAME = L"NotifyCenterPanelControl";

NotificationPanel::NotificationPanel()
    : hWnd_(nullptr)
    , hParent_(nullptr)
    , hInstance_(nullptr)
    , scrollPos_(0)
    , totalHeight_(0)
    , hoveredIndex_(-1)
    , aggregationEnabled_(false)
    , accentColor_(RGB(0, 120, 215))
    , backgroundBrush_(nullptr)
{
}

NotificationPanel::~NotificationPanel() {
    Destroy();
}

bool NotificationPanel::Create(HWND hParent, HINSTANCE hInstance) {
    hParent_ = hParent;
    hInstance_ = hInstance;

    WNDCLASSEX wcex = {};
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = PanelProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = CreateSolidBrush(RGB(245, 245, 245));
    wcex.lpszClassName = PANEL_CLASS_NAME;

    if (!RegisterClassEx(&wcex)) {
        return false;
    }

    RECT parentRect;
    GetClientRect(hParent, &parentRect);

    int sidebarWidth = 200;
    int toolbarHeight = 40;
    int statusbarHeight = 24;

    hWnd_ = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        PANEL_CLASS_NAME,
        nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL,
        sidebarWidth, toolbarHeight,
        parentRect.right - sidebarWidth,
        parentRect.bottom - toolbarHeight - statusbarHeight,
        hParent,
        nullptr,
        hInstance,
        this
    );

    if (!hWnd_) {
        return false;
    }

    SetWindowLongPtr(hWnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

    backgroundBrush_ = CreateSolidBrush(RGB(245, 245, 245));

    return true;
}

void NotificationPanel::Destroy() {
    if (backgroundBrush_) {
        DeleteObject(backgroundBrush_);
        backgroundBrush_ = nullptr;
    }

    if (hWnd_) {
        DestroyWindow(hWnd_);
        hWnd_ = nullptr;
    }
}

void NotificationPanel::SetNotifications(const std::vector<NotificationItem>& items) {
    notifications_ = items;
    CalculateLayout();
}

void NotificationPanel::AddNotification(const NotificationItem& item) {
    notifications_.push_back(item);
    CalculateLayout();
    Refresh();
}

void NotificationPanel::RemoveNotification(const std::wstring& id) {
    auto it = std::find_if(notifications_.begin(), notifications_.end(),
        [&id](const NotificationItem& item) { return item.id == id; });

    if (it != notifications_.end()) {
        notifications_.erase(it);
        CalculateLayout();
        Refresh();
    }
}

void NotificationPanel::UpdateNotification(const NotificationItem& item) {
    auto it = std::find_if(notifications_.begin(), notifications_.end(),
        [&item](const NotificationItem& i) { return i.id == item.id; });

    if (it != notifications_.end()) {
        *it = item;
        CalculateLayout();
        Refresh();
    }
}

void NotificationPanel::ClearAll() {
    notifications_.clear();
    cards_.clear();
    scrollPos_ = 0;
    totalHeight_ = 0;
    Refresh();
}

void NotificationPanel::Refresh() {
    if (hWnd_) {
        InvalidateRect(hWnd_, nullptr, TRUE);
        UpdateWindow(hWnd_);
    }
}

void NotificationPanel::ScrollToTop() {
    scrollPos_ = 0;
    Refresh();
}

void NotificationPanel::ScrollToBottom() {
    RECT rect;
    GetClientRect(hWnd_, &rect);
    scrollPos_ = max(0, totalHeight_ - rect.bottom + rect.top);
    Refresh();
}

HWND NotificationPanel::GetHandle() const {
    return hWnd_;
}

void NotificationPanel::SetAccentColor(COLORREF color) {
    accentColor_ = color;
    Refresh();
}

void NotificationPanel::SetAggregationEnabled(bool enabled) {
    aggregationEnabled_ = enabled;
    CalculateLayout();
    Refresh();
}

void NotificationPanel::SetHoveredCardIndex(int index) {
    hoveredIndex_ = index;
}

int NotificationPanel::GetHoveredCardIndex() const {
    return hoveredIndex_;
}

LRESULT CALLBACK NotificationPanel::PanelProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    NotificationPanel* self = nullptr;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        self = static_cast<NotificationPanel*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hWnd_ = hWnd;
    } else {
        self = reinterpret_cast<NotificationPanel*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
    }

    if (self) {
        return self->HandleMessage(hWnd, uMsg, wParam, lParam);
    }

    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

LRESULT NotificationPanel::HandleMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_PAINT:
        OnPaint(hWnd);
        return 0;

    case WM_SIZE:
        OnSize(hWnd, wParam, lParam);
        return 0;

    case WM_MOUSEMOVE:
        OnMouseMove(hWnd, wParam, lParam);
        return 0;

    case WM_LBUTTONDOWN:
        OnLButtonDown(hWnd, wParam, lParam);
        return 0;

    case WM_LBUTTONUP:
        OnLButtonUp(hWnd, wParam, lParam);
        return 0;

    case WM_MOUSELEAVE:
        OnMouseLeave(hWnd);
        return 0;

    case WM_VSCROLL:
        switch (LOWORD(wParam)) {
        case SB_LINEUP:
            scrollPos_ = max(0, scrollPos_ - SCROLL_STEP);
            break;
        case SB_LINEDOWN:
            scrollPos_ += SCROLL_STEP;
            break;
        case SB_PAGEUP:
            scrollPos_ = max(0, scrollPos_ - 100);
            break;
        case SB_PAGEDOWN:
            scrollPos_ += 100;
            break;
        case SB_TOP:
            scrollPos_ = 0;
            break;
        case SB_BOTTOM:
            scrollPos_ = totalHeight_;
            break;
        case SB_THUMBTRACK:
            scrollPos_ = HIWORD(wParam);
            break;
        }
        {
            RECT rect;
            GetClientRect(hWnd, &rect);
            int maxScroll = max(0, totalHeight_ - (rect.bottom - rect.top));
            scrollPos_ = min(scrollPos_, maxScroll);

            SCROLLINFO si = {};
            si.cbSize = sizeof(si);
            si.fMask = SIF_POS;
            si.nPos = scrollPos_;
            SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
        }
        Refresh();
        return 0;

    case WM_MOUSEWHEEL:
        {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            scrollPos_ = max(0, scrollPos_ - delta / 2);

            RECT rect;
            GetClientRect(hWnd, &rect);
            int maxScroll = max(0, totalHeight_ - (rect.bottom - rect.top));
            scrollPos_ = min(scrollPos_, maxScroll);

            SCROLLINFO si = {};
            si.cbSize = sizeof(si);
            si.fMask = SIF_POS;
            si.nPos = scrollPos_;
            SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
        }
        Refresh();
        return 0;

    default:
        return DefWindowProc(hWnd, uMsg, wParam, lParam);
    }
}

void NotificationPanel::OnPaint(HWND hWnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    DrawBackground(hdc);

    for (size_t i = 0; i < cards_.size(); i++) {
        int yPos = cards_[i].rect.top - scrollPos_;
        int cardHeight = cards_[i].rect.bottom - cards_[i].rect.top;
        if (yPos < cardHeight && yPos > -cardHeight) {
            DrawCard(hdc, cards_[i], yPos);
        }
    }

    EndPaint(hWnd, &ps);
}

void NotificationPanel::OnSize(HWND hWnd, WPARAM wParam, LPARAM lParam) {
    CalculateLayout();
    Refresh();
}

void NotificationPanel::OnMouseMove(HWND hWnd, WPARAM wParam, LPARAM lParam) {
    int x = LOWORD(lParam);
    int y = HIWORD(lParam);

    int newHover = HitTest(x, y + scrollPos_);
    if (newHover != hoveredIndex_) {
        hoveredIndex_ = newHover;
        Refresh();
    }
}

void NotificationPanel::OnLButtonDown(HWND hWnd, WPARAM wParam, LPARAM lParam) {
}

void NotificationPanel::OnLButtonUp(HWND hWnd, WPARAM wParam, LPARAM lParam) {
}

void NotificationPanel::OnMouseLeave(HWND hWnd) {
    hoveredIndex_ = -1;
    Refresh();
}

void NotificationPanel::DrawCard(HDC hdc, const NotificationCard& card, int yPos) {
    RECT cardRect = card.rect;
    cardRect.top = yPos;
    cardRect.bottom = yPos + CARD_HEIGHT;

    HBRUSH cardBrush = nullptr;
    HBRUSH borderBrush = nullptr;

    if (hoveredIndex_ >= 0 && cards_[hoveredIndex_].id == card.id) {
        cardBrush = CreateSolidBrush(RGB(255, 255, 255));
        borderBrush = CreateSolidBrush(accentColor_);
    } else if (!card.isRead) {
        cardBrush = CreateSolidBrush(RGB(252, 252, 252));
        borderBrush = CreateSolidBrush(RGB(220, 220, 220));
    } else {
        cardBrush = CreateSolidBrush(RGB(248, 248, 248));
        borderBrush = CreateSolidBrush(RGB(230, 230, 230));
    }

    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(220, 220, 220));
    HPEN oldPen = (HPEN)SelectObject(hdc, borderPen);

    if (!card.isRead) {
        HPEN accentPen = CreatePen(PS_SOLID, 3, accentColor_);
        SelectObject(hdc, accentPen);
        Rectangle(hdc, cardRect.left, cardRect.top, cardRect.left + 4, cardRect.bottom);
        DeleteObject(accentPen);
        SelectObject(hdc, borderPen);
    }

    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, cardBrush);
    Rectangle(hdc, cardRect.left, cardRect.top, cardRect.right, cardRect.bottom);

    COLORREF oldColor = SetTextColor(hdc, RGB(30, 30, 30));

    HFONT hAppFont = CreateFont(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HFONT hTitleFont = CreateFont(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HFONT hMessageFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HFONT hTimeFont = CreateFont(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    int textX = cardRect.left + CARD_PADDING + CARD_ICON_SIZE + CARD_PADDING;
    int textY = cardRect.top + CARD_PADDING;

    HFONT oldFont = (HFONT)SelectObject(hdc, hAppFont);
    SetTextColor(hdc, accentColor_);
    TextOut(hdc, textX, textY, card.appName.c_str(), static_cast<int>(card.appName.length()));

    SelectObject(hdc, hTimeFont);
    SetTextColor(hdc, RGB(120, 120, 120));
    TextOut(hdc, cardRect.right - 100, textY, card.timeString.c_str(), static_cast<int>(card.timeString.length()));

    textY += 20;
    SelectObject(hdc, hTitleFont);
    SetTextColor(hdc, RGB(30, 30, 30));

    std::wstring displayTitle = card.title;
    if (card.isAggregated && card.groupCount > 1) {
        displayTitle += L" (" + std::to_wstring(card.groupCount) + L")";
    }
    TextOut(hdc, textX, textY, displayTitle.c_str(), static_cast<int>(displayTitle.length()));

    textY += 22;
    SelectObject(hdc, hMessageFont);
    SetTextColor(hdc, RGB(80, 80, 80));

    RECT messageRect;
    messageRect.left = textX;
    messageRect.top = textY;
    messageRect.right = cardRect.right - CARD_PADDING;
    messageRect.bottom = cardRect.bottom - CARD_PADDING;

    DrawText(hdc, card.message.c_str(), -1, &messageRect, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);

    SelectObject(hdc, oldFont);
    SetTextColor(hdc, oldColor);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(hAppFont);
    DeleteObject(hTitleFont);
    DeleteObject(hMessageFont);
    DeleteObject(hTimeFont);
    DeleteObject(cardBrush);
    DeleteObject(borderBrush);
    DeleteObject(borderPen);
}

void NotificationPanel::DrawBackground(HDC hdc) {
    RECT rect;
    GetClientRect(hWnd_, &rect);
    FillRect(hdc, &rect, backgroundBrush_);
}

void NotificationPanel::CalculateLayout() {
    if (!hWnd_) {
        return;
    }

    cards_.clear();

    RECT clientRect;
    GetClientRect(hWnd_, &clientRect);

    int cardWidth = clientRect.right - clientRect.left - 2 * CARD_MARGIN;
    int yPos = CARD_MARGIN;

    for (const auto& item : notifications_) {
        NotificationCard card;
        card.id = item.id;
        card.appName = item.sourceApp;
        card.title = item.title;
        card.message = item.message;
        card.timeString = FormatTimeString(item.timestamp);
        card.hIcon = nullptr;
        card.isRead = item.isRead;
        card.isAggregated = aggregationEnabled_ && item.groupCount > 1;
        card.groupCount = item.groupCount;

        card.rect.left = CARD_MARGIN;
        card.rect.top = yPos;
        card.rect.right = CARD_MARGIN + cardWidth;
        card.rect.bottom = yPos + CARD_HEIGHT;

        cards_.push_back(card);
        yPos += CARD_HEIGHT + CARD_MARGIN;
    }

    totalHeight_ = yPos + CARD_MARGIN;

    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE;
    si.nMin = 0;
    si.nMax = totalHeight_;
    si.nPage = clientRect.bottom - clientRect.top;
    SetScrollInfo(hWnd_, SB_VERT, &si, TRUE);
}

int NotificationPanel::HitTest(int x, int y) {
    for (size_t i = 0; i < cards_.size(); i++) {
        if (x >= cards_[i].rect.left && x <= cards_[i].rect.right &&
            y >= cards_[i].rect.top && y <= cards_[i].rect.bottom) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::wstring NotificationPanel::FormatTimeString(const FILETIME& ft) {
    SYSTEMTIME st;
    FileTimeToSystemTime(&ft, &st);

    SYSTEMTIME now;
    GetLocalTime(&now);

    ULONGLONG fileTime1, fileTime2;
    FileTimeToLocalFileTime(&ft, reinterpret_cast<LPFILETIME>(&fileTime1));
    FileTimeToLocalFileTime(reinterpret_cast<LPFILETIME>(&now), reinterpret_cast<LPFILETIME>(&fileTime2));

    ULONGLONG diff = fileTime2 > fileTime1 ? fileTime2 - fileTime1 : 0;
    ULONGLONG diffSeconds = diff / 10000000;

    std::wstringstream ss;

    if (diffSeconds < 60) {
        ss << L"Just now";
    } else if (diffSeconds < 3600) {
        ss << (diffSeconds / 60) << L"m ago";
    } else if (diffSeconds < 86400) {
        ss << (diffSeconds / 3600) << L"h ago";
    } else if (diffSeconds < 604800) {
        ss << (diffSeconds / 86400) << L"d ago";
    } else {
        ss << st.wMonth << L"/" << st.wDay << L"/" << st.wYear;
    }

    return ss.str();
}
