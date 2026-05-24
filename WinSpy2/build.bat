@echo off
echo Building WinSpy Tool...
cl /EHsc /O2 /std:c++17 WinSpy.cpp user32.lib comctl32.lib /link /subsystem:windows /out:WinSpy.exe
if %errorlevel% equ 0 (
    echo Build successful!
    echo Run WinSpy.exe to start the application.
) else (
    echo Build failed!
)
pause
