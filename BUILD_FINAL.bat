@echo off
REM Final build script with all environment setup

echo ========================================
echo ESP32 Aquaponics - Building Firmware
echo ========================================
echo.

REM Fix Git ownership issue
git config --global --add safe.directory C:/esp/esp-idf >nul 2>&1

REM Set all ESP-IDF environment variables
set IDF_PATH=C:\esp\esp-idf
set IDF_PYTHON_ENV_PATH=C:\Espressif\python_env\idf5.1_py3.14_env
set ESP_IDF_VERSION=5.1
set IDF_CCACHE_ENABLE=1

REM Add ESP-IDF tools to PATH
set PATH=%IDF_PYTHON_ENV_PATH%\Scripts;%IDF_PATH%\tools;%PATH%
set PATH=C:\Espressif\tools\xtensa-esp32-elf\esp-12.2.0_20230208\xtensa-esp32-elf\bin;%PATH%
set PATH=C:\Espressif\tools\cmake\3.24.0\bin;%PATH%
set PATH=C:\Espressif\tools\ninja\1.10.2\;%PATH%

REM Change to project directory
cd /d "%~dp0"

echo ESP-IDF: %IDF_PATH%
echo Version: %ESP_IDF_VERSION%
echo.

REM Try to use idf.py with proper environment
echo Attempting build...
echo.

REM Use Python to run idf.py with environment check bypass
set IDF_CCACHE_ENABLE=1
"%IDF_PYTHON_ENV_PATH%\Scripts\python.exe" "%IDF_PATH%\tools\idf.py" --version >nul 2>&1

if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Cannot run idf.py
    echo.
    echo Please use ESP-IDF Command Prompt instead:
    echo   1. Open "ESP-IDF 5.1 CMD" from Start Menu
    echo   2. Run: cd C:\Users\Donfrass\Desktop\aquaponics
    echo   3. Run: idf.py build
    echo.
    pause
    exit /b 1
)

REM Actually, let's use cmake directly since idf.py has restrictions
echo Using CMake directly...
echo.

if not exist "build" mkdir build
cd build

cmake -G "Ninja" ^
    -DCMAKE_TOOLCHAIN_FILE="%IDF_PATH%\tools\cmake\toolchain-esp32.cmake" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DIDF_TARGET=esp32 ^
    ".."

if %ERRORLEVEL% EQU 0 (
    echo.
    echo Running Ninja build...
    ninja
    if %ERRORLEVEL% EQU 0 (
        echo.
        echo ========================================
        echo Build successful!
        echo ========================================
        echo.
        cd ..
        if exist "build\aquaponics.bin" (
            echo Binary created: build\aquaponics.bin
            dir "build\aquaponics.bin"
        )
    ) else (
        echo.
        echo Build failed during compilation.
    )
) else (
    echo.
    echo CMake configuration failed.
)

cd ..
pause

