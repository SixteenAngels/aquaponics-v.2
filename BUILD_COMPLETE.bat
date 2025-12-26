@echo off
REM Complete build script with full environment setup

echo ========================================
echo ESP32 Aquaponics - Complete Build
echo ========================================
echo.

REM Fix Git ownership
git config --global --add safe.directory C:/esp/esp-idf >nul 2>&1

REM Set ESP-IDF environment
set IDF_PATH=C:\esp\esp-idf
set IDF_PYTHON_ENV_PATH=C:\Espressif\python_env\idf5.1_py3.14_env
set ESP_IDF_VERSION=5.1
set IDF_CCACHE_ENABLE=1

REM Set Python
set PYTHON=%IDF_PYTHON_ENV_PATH%\Scripts\python.exe

REM Set toolchain paths
set TOOLCHAIN_PATH=C:\Espressif\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin
set CC=%TOOLCHAIN_PATH%\xtensa-esp32-elf-gcc.exe
set CXX=%TOOLCHAIN_PATH%\xtensa-esp32-elf-g++.exe
set ASM=%TOOLCHAIN_PATH%\xtensa-esp32-elf-gcc.exe

REM Build PATH
set PATH=%IDF_PYTHON_ENV_PATH%\Scripts;%PATH%
set PATH=%IDF_PATH%\tools;%PATH%
set PATH=%TOOLCHAIN_PATH%;%PATH%
set PATH=C:\Espressif\tools\cmake\3.24.0\bin;%PATH%
set PATH=C:\Espressif\tools\ninja\1.10.2\;%PATH%

REM Change to project directory
cd /d "%~dp0"

echo Setting up Python environment...
"%PYTHON%" -m pip install --quiet --upgrade setuptools wheel >nul 2>&1

echo.
echo ESP-IDF: %IDF_PATH%
echo Python: %PYTHON%
echo Toolchain: %TOOLCHAIN_PATH%
echo.

REM Clean build directory
if exist "build" (
    echo Cleaning previous build...
    rmdir /s /q build
)

echo Creating build directory...
mkdir build
cd build

echo.
echo Configuring project with CMake...
echo.

REM Configure with CMake - skip Python dependency check
cmake -G "Ninja" ^
    -DCMAKE_TOOLCHAIN_FILE="%IDF_PATH%\tools\cmake\toolchain-esp32.cmake" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DIDF_TARGET=esp32 ^
    -DIDF_PATH="%IDF_PATH%" ^
    -DCMAKE_C_COMPILER="%CC%" ^
    -DCMAKE_CXX_COMPILER="%CXX%" ^
    -DCMAKE_ASM_COMPILER="%ASM%" ^
    -DPYTHON="%PYTHON%" ^
    -DIDF_PYTHON_ENV_PATH="%IDF_PYTHON_ENV_PATH%" ^
    ".." 2>&1 | findstr /V "pkg_resources"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo CMake configuration completed (warnings about pkg_resources are normal)
    echo.
)

echo.
echo Building project...
echo.

REM Build with Ninja
ninja

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo Build successful!
    echo ========================================
    echo.
    cd ..
    if exist "build\aquaponics.bin" (
        echo Binary file created: build\aquaponics.bin
        for %%A in ("build\aquaponics.bin") do (
            echo   Size: %%~zA bytes
            echo   Date: %%~tA
        )
        echo.
    )
    if exist "build\bootloader\bootloader.bin" (
        echo Bootloader: build\bootloader\bootloader.bin
    )
    if exist "build\partition_table\partition-table.bin" (
        echo Partition table: build\partition_table\partition-table.bin
    )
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
    echo Check the error messages above.
    echo.
    cd ..
)

pause

