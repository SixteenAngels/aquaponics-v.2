@echo off
REM Build script using ESP-IDF Command Prompt environment

echo ========================================
echo ESP32 Aquaponics - Building Firmware
echo ========================================
echo.

cd /d "%~dp0"

REM Try to find and use ESP-IDF Command Prompt
if exist "C:\esp\esp-idf\export.bat" (
    echo Setting up ESP-IDF environment...
    call "C:\esp\esp-idf\export.bat"
    echo.
    echo Building project...
    echo.
    idf.py build
    if %ERRORLEVEL% EQU 0 (
        echo.
        echo ========================================
        echo Build successful!
        echo ========================================
        echo.
        echo Binary files created:
        echo   build\aquaponics.bin
        echo   build\bootloader\bootloader.bin
        echo   build\partition_table\partition-table.bin
        echo.
    ) else (
        echo.
        echo ========================================
        echo Build failed!
        echo ========================================
        echo.
    )
) else (
    echo ERROR: ESP-IDF export.bat not found at C:\esp\esp-idf
    echo.
    echo Please use ESP-IDF Command Prompt instead:
    echo   1. Open "ESP-IDF 5.1 CMD" from Start Menu
    echo   2. Navigate to: cd C:\Users\Donfrass\Desktop\aquaponics
    echo   3. Run: idf.py build
    echo.
    pause
)

