@echo off
REM Direct build using ESP-IDF Python environment

setlocal EnableDelayedExpansion

echo ========================================
echo Building ESP32 Aquaponics Firmware
echo ========================================
echo.

REM Set ESP-IDF environment variables
set IDF_PATH=C:\esp\esp-idf
set IDF_PYTHON_ENV_PATH=C:\Espressif\python_env\idf5.1_py3.14_env
set PATH=%IDF_PYTHON_ENV_PATH%\Scripts;%IDF_PATH%\tools;%PATH%

REM Change to project directory
cd /d "%~dp0"

echo Using ESP-IDF: %IDF_PATH%
echo Python: %IDF_PYTHON_ENV_PATH%\Scripts\python.exe
echo.

REM Use Python to run idf.py directly
"%IDF_PYTHON_ENV_PATH%\Scripts\python.exe" "%IDF_PATH%\tools\idf.py" build

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo Build successful!
    echo ========================================
    echo.
    if exist "build\aquaponics.bin" (
        echo Binary file created: build\aquaponics.bin
        for %%A in ("build\aquaponics.bin") do echo Size: %%~zA bytes
    )
) else (
    echo.
    echo ========================================
    echo Build failed!
    echo ========================================
    echo.
    echo Please check the error messages above.
    echo.
)

pause

