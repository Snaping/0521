@echo off
echo Building Local Proxy Server with MinGW...

set CXXFLAGS=-std=c++17 -O2 -Wall -Wextra -Iinclude
set LDFLAGS=-lws2_32 -lgdi32 -lcomctl32 -luser32 -mwindows

set SOURCES=src/common.cpp src/logger.cpp src/auth.cpp src/filter.cpp src/traffic.cpp src/socks5.cpp src/httpproxy.cpp src/proxy_server.cpp src/gui.cpp src/main.cpp

if not exist dist mkdir dist

g++ %CXXFLAGS% %SOURCES% -o dist/LocalProxy.exe %LDFLAGS%

if %errorlevel% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo Build completed successfully!
echo Executable: dist\LocalProxy.exe
pause
