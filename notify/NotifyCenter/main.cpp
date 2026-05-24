#include <windows.h>
#include <shellapi.h>
#include "MainWindow.h"
#include "resource.h"

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    CoInitialize(nullptr);

    MainWindow& mainWindow = MainWindow::GetInstance();

    if (!mainWindow.Create(hInstance, nCmdShow)) {
        MessageBox(nullptr, L"Failed to create main window.", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    bool showMainWindow = true;
    for (int i = 0; i < argc; i++) {
        if (_wcsicmp(argv[i], L"/tray") == 0) {
            showMainWindow = false;
            break;
        }
    }

    LocalFree(argv);

    if (!showMainWindow) {
        mainWindow.Hide();
    }

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        if (!IsDialogMessage(msg.hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    CoUninitialize();

    return static_cast<int>(msg.wParam);
}
