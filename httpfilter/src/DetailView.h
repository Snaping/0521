#pragma once
#include "Common.h"
#include <commctrl.h>

class DetailView {
public:
    DetailView();
    ~DetailView();

    bool create(HWND parent, int x, int y, int width, int height);
    HWND getHandle() const { return m_hwnd; }

    void showTransaction(const HttpTransaction* tx);
    void clear();
    void updateSize(int x, int y, int width, int height);

private:
    HWND m_hwnd;
    HWND m_tabControl;
    HWND m_requestHeadersEdit;
    HWND m_requestBodyEdit;
    HWND m_responseHeadersEdit;
    HWND m_responseBodyEdit;
    HWND m_rawEdit;

    const HttpTransaction* m_currentTx;

    void createTabs();
    void createTabContent();
    void updateTabContent();
    void setEditText(HWND hEdit, const std::string& text);
    std::string formatHeaders(const std::vector<HttpHeader>& headers);
};
