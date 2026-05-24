@echo off
chcp 65001 >nul

echo ============================================
echo   Notification Enhancement Center - Build
echo ============================================
echo.

setlocal enabledelayedexpansion

rem Find MSBuild
set "MSBUILD_PATH="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" 2^>nul`) do (
    set "MSBUILD_PATH=%%i"
)

if "%MSBUILD_PATH%"=="" (
    echo Error: MSBuild not found. Please install Visual Studio 2022.
    pause
    exit /b 1
)

echo Using MSBuild: %MSBUILD_PATH%
echo.

rem Build configuration
set "CONFIGURATION=Release"
set "PLATFORM=x64"

if "%~1"=="Debug" set "CONFIGURATION=Debug"
if "%~1"=="Release" set "CONFIGURATION=Release"
if "%~2"=="x86" set "PLATFORM=x86"
if "%~2"=="x64" set "PLATFORM=x64"

echo Building configuration: %CONFIGURATION%|%PLATFORM%
echo.

rem Clean previous build
echo Cleaning previous build...
"%MSBUILD_PATH%" "NotifyCenter.sln" /t:Clean /p:Configuration=%CONFIGURATION% /p:Platform=%PLATFORM% /v:minimal /nologo
if %errorlevel% neq 0 (
    echo.
    echo Warning: Clean failed. Continuing...
    echo.
)

rem Build
echo Building...
"%MSBUILD_PATH%" "NotifyCenter.sln" /t:Build /p:Configuration=%CONFIGURATION% /p:Platform=%PLATFORM% /v:minimal /nologo

if %errorlevel% equ 0 (
    echo.
    echo ============================================
    echo   Build successful!
    echo ============================================
    echo.
    echo Output: build\%CONFIGURATION%\NotifyCenter.exe
    echo.
) else (
    echo.
    echo ============================================
    echo   Build failed with error code %errorlevel%
    echo ============================================
    echo.
)

pause
