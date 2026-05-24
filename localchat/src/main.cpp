#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <commctrl.h>
#include "../include/MainWindow.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icex);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        MessageBox(NULL, L"WinSock初始化失败!", L"错误", MB_ICONERROR);
        return 1;
    }

    MainWindow* mainWindow = new MainWindow(hInstance);
    if (!mainWindow->Create()) {
        MessageBox(NULL, L"创建主窗口失败!", L"错误", MB_ICONERROR);
        delete mainWindow;
        WSACleanup();
        return 1;
    }

    mainWindow->Show(nCmdShow);
    mainWindow->RunMessageLoop();

    delete mainWindow;
    WSACleanup();

    return 0;
}
