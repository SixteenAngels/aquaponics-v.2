@echo off
REM ESP-IDF Aquaponics Build Script for Windows

echo ========================================
echo ESP32 Aquaponics System - Build Script
echo ========================================
echo.

REM Check if ESP-IDF is set up
if "%IDF_PATH%"=="" (
    echo ERROR: ESP-IDF environment not set up!
    echo.
    echo Please run ESP-IDF setup first:
    echo   1. Install ESP-IDF (if not installed)
    echo   2. Run: . %IDF_PATH%\export.ps1
    echo   3. Or run this from ESP-IDF Command Prompt
    echo.
    pause
    exit /b 1
)

echo ESP-IDF Path: %IDF_PATH%
echo.

REM Change to project directory
cd /d "%~dp0"

echo Building project...
echo.

REM Build the project
idf.py build

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo Build successful!
    echo ========================================
    echo.
    echo Binary files location:
    echo   build\aquaponics.bin
    echo   build\bootloader\bootloader.bin
    echo   build\partition_table\partition-table.bin
    echo.
    echo To flash the device:
    echo   idf.py flash
    echo.
    echo To flash and monitor:
    echo   idf.py flash monitor
    echo.
) else (
    echo.
    echo ========================================
    echo Build failed!
    echo ========================================
    echo.
)

pause

