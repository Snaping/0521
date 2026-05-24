#pragma once
#include "Common.h"
#include <commctrl.h>

class RequestList {
public:
    RequestList();
    ~RequestList();

    bool create(HWND parent, int x, int y, int width, int height);
    HWND getHandle() const { return m_hwnd; }

    void addTransaction(const HttpTransaction& tx);
    void clear();
    size_t getCount() const;
    const HttpTransaction* getTransaction(size_t index) const;
    int getSelectedIndex() const;
    void setTransactions(const std::vector<HttpTransaction>& transactions);

private:
    HWND m_hwnd;
    std::vector<HttpTransaction> m_transactions;

    void setupColumns();
    void insertItem(size_t index, const HttpTransaction& tx);
    void updateItem(size_t index, const HttpTransaction& tx);
};
