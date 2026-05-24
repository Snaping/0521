#include "MainWindow.h"
#include <windows.h>

LONG WINAPI MyUnhandledExceptionFilter(_In_ PEXCEPTION_POINTERS ExceptionInfo) {
    return EXCEPTION_EXECUTE_HANDLER;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    SetUnhandledExceptionFilter(MyUnhandledExceptionFilter);

    MainWindow mainWindow;
    
    if (!mainWindow.Create(hInstance)) {
        return 1;
    }

    mainWindow.Show(nCmdShow);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
