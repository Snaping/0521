#ifndef GUI_H
#define GUI_H

#include "common.h"

#define IDC_TAB_CONTROL 1001
#define IDC_CONNECTIONS_LIST 1002
#define IDC_TRAFFIC_CHART 1003
#define IDC_LOG_EDIT 1004
#define IDC_START_BUTTON 1005
#define IDC_STOP_BUTTON 1006
#define IDC_PORT_EDIT 1007
#define IDC_HTTP_PORT_EDIT 1008
#define IDC_USER_EDIT 1009
#define IDC_PASS_EDIT 1010
#define IDC_AUTH_CHECK 1011
#define IDC_BLACKLIST_CHECK 1012
#define IDC_WHITELIST_CHECK 1013
#define IDC_RATE_LIMIT_CHECK 1014
#define IDC_UPLOAD_LIMIT_EDIT 1015
#define IDC_DOWNLOAD_LIMIT_EDIT 1016
#define IDC_BLACKLIST_EDIT 1017
#define IDC_WHITELIST_EDIT 1018
#define IDC_ADD_BLACKLIST 1019
#define IDC_REMOVE_BLACKLIST 1020
#define IDC_ADD_WHITELIST 1021
#define IDC_REMOVE_WHITELIST 1022

class ProxyGUI {
public:
    static bool Init(HINSTANCE hInstance);
    static HWND GetMainWindow();
    static void UpdateConnectionsList();
    static void UpdateTrafficChart();
    static void AddLogMessage(const char* message);
    
private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK TabProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData);
    static void CreateControls(HWND hwnd);
    static void DrawTrafficChart(HWND hwnd, HDC hdc);
    static void OnStart(HWND hwnd);
    static void OnStop(HWND hwnd);
    static void LoadConfig(HWND hwnd);
    static void SaveConfig(HWND hwnd);
};

#endif
