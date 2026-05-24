#pragma once
#include "Common.h"
#include "ProxyServer.h"
#include "SystemProxy.h"
#include "RequestList.h"
#include "DetailView.h"
#include "HarExporter.h"

#define ID_TOOLBAR_CAPTURE 10001
#define ID_TOOLBAR_CLEAR   10002
#define ID_TOOLBAR_SAVE    10003
#define ID_TOOLBAR_REPLAY  10004
#define ID_TOOLBAR_FILTER  10005

#define IDD_FILTER_DIALOG  20001
#define IDC_FILTER_HOST    20002
#define IDC_FILTER_METHOD  20003
#define IDC_FILTER_STATUS  20004
#define IDC_FILTER_URL     20005
#define IDC_FILTER_ENABLE  20006

class MainWindow {
public:
    static MainWindow& instance();

    bool create(HINSTANCE hInstance, int nCmdShow);
    HWND getHandle() const { return m_hwnd; }

    void onTransactionAdded(const HttpTransaction& tx);
    void updateUI();

    struct FilterSettings {
        bool enabled;
        std::wstring host;
        std::wstring method;
        std::wstring status;
        std::wstring url;
        FilterSettings() : enabled(false) {}
    };

    const FilterSettings& getFilterSettings() const { return m_filterSettings; }
    void setFilterSettings(const FilterSettings& settings) { m_filterSettings = settings; applyFilter(); }

private:
    MainWindow();
    ~MainWindow();

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void registerClass(HINSTANCE hInstance);
    void createControls();
    void createToolbar();
    void createMenu();

    void onSize(WPARAM wParam, LPARAM lParam);
    void onCommand(WPARAM wParam, LPARAM lParam);
    void onNotify(WPARAM wParam, LPARAM lParam);
    void onClose();
    void onDestroy();

    void toggleCapture();
    void clearAll();
    void saveToHar();
    void replaySelected();
    void showFilterDialog();

    void updateLayout();
    int getToolbarHeight() const;

    HWND m_hwnd;
    HWND m_toolbar;
    HWND m_statusBar;
    HWND m_splitter;

    RequestList m_requestList;
    DetailView m_detailView;

    ProxyServer m_proxyServer;
    bool m_capturing;

    int m_splitterPos;
    bool m_draggingSplitter;

    std::mutex m_uiMutex;
    std::vector<HttpTransaction> m_pendingTransactions;

    FilterSettings m_filterSettings;
    bool matchesFilter(const HttpTransaction& tx) const;
    void applyFilter();
    struct FilterDialogData;
    friend LRESULT CALLBACK FilterWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
};
