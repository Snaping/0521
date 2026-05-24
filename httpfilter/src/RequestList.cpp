#include "RequestList.h"

RequestList::RequestList() : m_hwnd(nullptr) {
}

RequestList::~RequestList() {
}

bool RequestList::create(HWND parent, int x, int y, int width, int height) {
    m_hwnd = CreateWindowEx(0, WC_LISTVIEW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER,
        x, y, width, height, parent, (HMENU)1001, GetModuleHandle(NULL), NULL);

    if (!m_hwnd) return false;

    ListView_SetExtendedListViewStyle(m_hwnd,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    setupColumns();
    return true;
}

void RequestList::setupColumns() {
    LVCOLUMN col = {0};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    col.iSubItem = 0;
    col.pszText = L"#";
    col.cx = 50;
    ListView_InsertColumn(m_hwnd, 0, &col);

    col.iSubItem = 1;
    col.pszText = L"状态";
    col.cx = 60;
    ListView_InsertColumn(m_hwnd, 1, &col);

    col.iSubItem = 2;
    col.pszText = L"协议";
    col.cx = 60;
    ListView_InsertColumn(m_hwnd, 2, &col);

    col.iSubItem = 3;
    col.pszText = L"主机";
    col.cx = 150;
    ListView_InsertColumn(m_hwnd, 3, &col);

    col.iSubItem = 4;
    col.pszText = L"URL";
    col.cx = 250;
    ListView_InsertColumn(m_hwnd, 4, &col);

    col.iSubItem = 5;
    col.pszText = L"方法";
    col.cx = 70;
    ListView_InsertColumn(m_hwnd, 5, &col);

    col.iSubItem = 6;
    col.pszText = L"类型";
    col.cx = 100;
    ListView_InsertColumn(m_hwnd, 6, &col);

    col.iSubItem = 7;
    col.pszText = L"大小";
    col.cx = 80;
    ListView_InsertColumn(m_hwnd, 7, &col);

    col.iSubItem = 8;
    col.pszText = L"时间";
    col.cx = 90;
    ListView_InsertColumn(m_hwnd, 8, &col);
}

void RequestList::addTransaction(const HttpTransaction& tx) {
    m_transactions.push_back(tx);
    insertItem(m_transactions.size() - 1, tx);
}

void RequestList::setTransactions(const std::vector<HttpTransaction>& transactions) {
    clear();
    for (const auto& tx : transactions) {
        addTransaction(tx);
    }
}

void RequestList::insertItem(size_t index, const HttpTransaction& tx) {
    LVITEM item = {0};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = (int)index;
    item.iSubItem = 0;
    item.lParam = (LPARAM)index;

    wchar_t buf[64];
    swprintf_s(buf, L"%llu", tx.id);
    item.pszText = buf;
    ListView_InsertItem(m_hwnd, &item);

    if (tx.hasResponse) {
        swprintf_s(buf, L"%d", tx.response.statusCode);
    } else {
        wcscpy_s(buf, L"-");
    }
    ListView_SetItemText(m_hwnd, (int)index, 1, buf);

    std::wstring proto = tx.request.isHttps ? L"HTTPS" : L"HTTP";
    ListView_SetItemText(m_hwnd, (int)index, 2, (LPWSTR)proto.c_str());

    ListView_SetItemText(m_hwnd, (int)index, 3, (LPWSTR)to_wstring(tx.getHost()).c_str());
    ListView_SetItemText(m_hwnd, (int)index, 4, (LPWSTR)to_wstring(tx.getUrl()).c_str());
    ListView_SetItemText(m_hwnd, (int)index, 5, (LPWSTR)to_wstring(tx.getMethod()).c_str());

    std::string contentType = tx.getContentType();
    if (contentType.empty()) contentType = "-";
    ListView_SetItemText(m_hwnd, (int)index, 6, (LPWSTR)to_wstring(contentType).c_str());

    swprintf_s(buf, L"%llu", tx.getBodySize());
    ListView_SetItemText(m_hwnd, (int)index, 7, buf);

    std::wstring timeStr = to_wstring(formatTime(tx.request.startTime));
    ListView_SetItemText(m_hwnd, (int)index, 8, (LPWSTR)timeStr.c_str());
}

void RequestList::updateItem(size_t index, const HttpTransaction& tx) {
    if (index >= m_transactions.size()) return;
    m_transactions[index] = tx;
    wchar_t buf[64];

    if (tx.hasResponse) {
        swprintf_s(buf, L"%d", tx.response.statusCode);
    } else {
        wcscpy_s(buf, L"-");
    }
    ListView_SetItemText(m_hwnd, (int)index, 1, buf);

    swprintf_s(buf, L"%llu", tx.getBodySize());
    ListView_SetItemText(m_hwnd, (int)index, 7, buf);
}

void RequestList::clear() {
    ListView_DeleteAllItems(m_hwnd);
    m_transactions.clear();
}

size_t RequestList::getCount() const {
    return m_transactions.size();
}

const HttpTransaction* RequestList::getTransaction(size_t index) const {
    if (index >= m_transactions.size()) return nullptr;
    return &m_transactions[index];
}

int RequestList::getSelectedIndex() const {
    return ListView_GetNextItem(m_hwnd, -1, LVNI_SELECTED);
}
