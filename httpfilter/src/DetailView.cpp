#include "DetailView.h"

DetailView::DetailView() : m_hwnd(nullptr), m_tabControl(nullptr), 
    m_requestHeadersEdit(nullptr), m_requestBodyEdit(nullptr),
    m_responseHeadersEdit(nullptr), m_responseBodyEdit(nullptr),
    m_rawEdit(nullptr), m_currentTx(nullptr) {
}

DetailView::~DetailView() {
}

bool DetailView::create(HWND parent, int x, int y, int width, int height) {
    m_hwnd = CreateWindowEx(0, WC_STATIC, L"",
        WS_CHILD | WS_VISIBLE | SS_WHITERECT,
        x, y, width, height, parent, (HMENU)1002, GetModuleHandle(NULL), NULL);

    if (!m_hwnd) return false;

    createTabs();
    createTabContent();
    return true;
}

void DetailView::createTabs() {
    RECT rc;
    GetClientRect(m_hwnd, &rc);

    m_tabControl = CreateWindowEx(0, WC_TABCONTROL, L"",
        WS_CHILD | WS_VISIBLE | TCS_FIXEDWIDTH,
        0, 0, rc.right - rc.left, rc.bottom - rc.top,
        m_hwnd, (HMENU)1003, GetModuleHandle(NULL), NULL);

    TCITEM tie = {0};
    tie.mask = TCIF_TEXT;

    tie.pszText = L"请求头";
    TabCtrl_InsertItem(m_tabControl, 0, &tie);

    tie.pszText = L"请求体";
    TabCtrl_InsertItem(m_tabControl, 1, &tie);

    tie.pszText = L"响应头";
    TabCtrl_InsertItem(m_tabControl, 2, &tie);

    tie.pszText = L"响应体";
    TabCtrl_InsertItem(m_tabControl, 3, &tie);

    tie.pszText = L"原始数据";
    TabCtrl_InsertItem(m_tabControl, 4, &tie);

    TabCtrl_SetItemSize(m_tabControl, 70, 22);
}

void DetailView::createTabContent() {
    RECT rcTab;
    GetClientRect(m_tabControl, &rcTab);
    TabCtrl_AdjustRect(m_tabControl, FALSE, &rcTab);

    int x = rcTab.left;
    int y = rcTab.top;
    int w = rcTab.right - rcTab.left;
    int h = rcTab.bottom - rcTab.top;

    DWORD editStyle = WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_READONLY;

    m_requestHeadersEdit = CreateWindowEx(WS_EX_CLIENTEDGE, WC_EDIT, L"",
        editStyle, x, y, w, h, m_hwnd, (HMENU)1004, GetModuleHandle(NULL), NULL);

    m_requestBodyEdit = CreateWindowEx(WS_EX_CLIENTEDGE, WC_EDIT, L"",
        editStyle, x, y, w, h, m_hwnd, (HMENU)1005, GetModuleHandle(NULL), NULL);

    m_responseHeadersEdit = CreateWindowEx(WS_EX_CLIENTEDGE, WC_EDIT, L"",
        editStyle, x, y, w, h, m_hwnd, (HMENU)1006, GetModuleHandle(NULL), NULL);

    m_responseBodyEdit = CreateWindowEx(WS_EX_CLIENTEDGE, WC_EDIT, L"",
        editStyle, x, y, w, h, m_hwnd, (HMENU)1007, GetModuleHandle(NULL), NULL);

    m_rawEdit = CreateWindowEx(WS_EX_CLIENTEDGE, WC_EDIT, L"",
        editStyle, x, y, w, h, m_hwnd, (HMENU)1008, GetModuleHandle(NULL), NULL);

    HFONT hFont = (HFONT)GetStockObject(ANSI_FIXED_FONT);
    SendMessage(m_requestHeadersEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_requestBodyEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_responseHeadersEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_responseBodyEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
    SendMessage(m_rawEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

    ShowWindow(m_requestHeadersEdit, SW_SHOW);
    ShowWindow(m_requestBodyEdit, SW_HIDE);
    ShowWindow(m_responseHeadersEdit, SW_HIDE);
    ShowWindow(m_responseBodyEdit, SW_HIDE);
    ShowWindow(m_rawEdit, SW_HIDE);
}

void DetailView::updateTabContent() {
    int sel = TabCtrl_GetCurSel(m_tabControl);

    ShowWindow(m_requestHeadersEdit, sel == 0 ? SW_SHOW : SW_HIDE);
    ShowWindow(m_requestBodyEdit, sel == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(m_responseHeadersEdit, sel == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(m_responseBodyEdit, sel == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(m_rawEdit, sel == 4 ? SW_SHOW : SW_HIDE);
}

void DetailView::showTransaction(const HttpTransaction* tx) {
    m_currentTx = tx;

    if (!tx) {
        clear();
        return;
    }

    std::string requestHeaders = tx->request.method + " " + tx->request.url + " " + tx->request.protocol + "\r\n\r\n" +
        formatHeaders(tx->request.headers);
    setEditText(m_requestHeadersEdit, requestHeaders);

    setEditText(m_requestBodyEdit, tx->request.body);

    if (tx->hasResponse) {
        std::string responseHeaders = tx->response.protocol + " " + std::to_string(tx->response.statusCode) + " " + tx->response.statusText + "\r\n\r\n" +
            formatHeaders(tx->response.headers);
        setEditText(m_responseHeadersEdit, responseHeaders);
        setEditText(m_responseBodyEdit, tx->response.body);
    } else {
        setEditText(m_responseHeadersEdit, "未收到响应");
        setEditText(m_responseBodyEdit, "");
    }

    std::string raw = "=== REQUEST ===\r\n" + tx->request.raw + "\r\n\r\n";
    if (tx->hasResponse) {
        raw += "=== RESPONSE ===\r\n" + tx->response.raw;
    }
    setEditText(m_rawEdit, raw);

    updateTabContent();
}

void DetailView::clear() {
    setEditText(m_requestHeadersEdit, "");
    setEditText(m_requestBodyEdit, "");
    setEditText(m_responseHeadersEdit, "");
    setEditText(m_responseBodyEdit, "");
    setEditText(m_rawEdit, "");
}

void DetailView::setEditText(HWND hEdit, const std::string& text) {
    std::wstring wtext = to_wstring(text);
    SetWindowTextW(hEdit, wtext.c_str());
    SendMessage(hEdit, EM_SETSEL, 0, 0);
    SendMessage(hEdit, EM_SCROLLCARET, 0, 0);
}

std::string DetailView::formatHeaders(const std::vector<HttpHeader>& headers) {
    std::string result;
    for (const auto& h : headers) {
        result += h.name + ": " + h.value + "\r\n";
    }
    return result;
}

void DetailView::updateSize(int x, int y, int width, int height) {
    SetWindowPos(m_hwnd, NULL, x, y, width, height, SWP_NOZORDER);

    RECT rc;
    GetClientRect(m_hwnd, &rc);
    SetWindowPos(m_tabControl, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOZORDER);

    RECT rcTab;
    GetClientRect(m_tabControl, &rcTab);
    TabCtrl_AdjustRect(m_tabControl, FALSE, &rcTab);

    int tx = rcTab.left;
    int ty = rcTab.top;
    int tw = rcTab.right - rcTab.left;
    int th = rcTab.bottom - rcTab.top;

    SetWindowPos(m_requestHeadersEdit, NULL, tx, ty, tw, th, SWP_NOZORDER);
    SetWindowPos(m_requestBodyEdit, NULL, tx, ty, tw, th, SWP_NOZORDER);
    SetWindowPos(m_responseHeadersEdit, NULL, tx, ty, tw, th, SWP_NOZORDER);
    SetWindowPos(m_responseBodyEdit, NULL, tx, ty, tw, th, SWP_NOZORDER);
    SetWindowPos(m_rawEdit, NULL, tx, ty, tw, th, SWP_NOZORDER);
}
