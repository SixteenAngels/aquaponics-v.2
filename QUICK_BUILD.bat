@echo off
REM Quick Build Script - Opens ESP-IDF Command Prompt with instructions

echo ========================================
echo ESP32 Aquaponics - Quick Build Guide
echo ========================================
echo.
echo ESP-IDF is installed at: C:\esp\esp-idf
echo.
echo To build the firmware:
echo.
echo 1. Open "ESP-IDF 5.1 CMD" from Start Menu
echo 2. Run these commands:
echo.
echo    cd C:\Users\Donfrass\Desktop\aquaponics
echo    idf.py build
echo.
echo ========================================
echo.
echo Would you like to open ESP-IDF Command Prompt now?
echo (This will open a new window)
echo.
pause

REM Try to find and open ESP-IDF Command Prompt
if exist "C:\Espressif\frameworks\esp-idf-v5.1\export.bat" (
    start cmd /k "cd C:\Users\Donfrass\Desktop\aquaponics && C:\Espressif\frameworks\esp-idf-v5.1\export.bat && echo Project directory: && cd && echo. && echo Run: idf.py build"
) else if exist "C:\esp\esp-idf\export.bat" (
    start cmd /k "cd C:\Users\Donfrass\Desktop\aquaponics && C:\esp\esp-idf\export.bat && echo Project directory: && cd && echo. && echo Run: idf.py build"
) else (
    echo.
    echo Could not find ESP-IDF Command Prompt.
    echo Please open it manually from Start Menu.
    echo.
    pause
)

