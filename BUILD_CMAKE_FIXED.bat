@echo off
REM Build using CMake with explicit compiler paths

echo ========================================
echo ESP32 Aquaponics - Building with CMake
echo ========================================
echo.

REM Fix Git ownership
git config --global --add safe.directory C:/esp/esp-idf >nul 2>&1

REM Set ESP-IDF paths
set IDF_PATH=C:\esp\esp-idf
set IDF_PYTHON_ENV_PATH=C:\Espressif\python_env\idf5.1_py3.14_env
set ESP_IDF_VERSION=5.1

REM Set explicit compiler paths
set TOOLCHAIN_PATH=C:\Espressif\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin
set CC=%TOOLCHAIN_PATH%\xtensa-esp32-elf-gcc.exe
set CXX=%TOOLCHAIN_PATH%\xtensa-esp32-elf-g++.exe
set ASM=%TOOLCHAIN_PATH%\xtensa-esp32-elf-gcc.exe

REM Add all required tools to PATH
set PATH=%IDF_PYTHON_ENV_PATH%\Scripts;%PATH%
set PATH=%IDF_PATH%\tools;%PATH%
set PATH=%TOOLCHAIN_PATH%;%PATH%
set PATH=C:\Espressif\tools\cmake\3.24.0\bin;%PATH%
set PATH=C:\Espressif\tools\ninja\1.10.2\;%PATH%

REM Set Python explicitly
set PYTHON=%IDF_PYTHON_ENV_PATH%\Scripts\python.exe

REM Change to project directory
cd /d "%~dp0"

echo ESP-IDF: %IDF_PATH%
echo Toolchain: %TOOLCHAIN_PATH%
echo.

REM Create build directory
if not exist "build" mkdir build
cd build

echo Configuring project with CMake...
echo.

REM Configure with CMake
cmake -G "Ninja" ^
    -DCMAKE_TOOLCHAIN_FILE="%IDF_PATH%\tools\cmake\toolchain-esp32.cmake" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DIDF_TARGET=esp32 ^
    -DIDF_PATH="%IDF_PATH%" ^
    -DCMAKE_C_COMPILER="%CC%" ^
    -DCMAKE_CXX_COMPILER="%CXX%" ^
    -DCMAKE_ASM_COMPILER="%ASM%" ^
    ".."

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo CMake configuration failed!
    echo Check the error messages above.
    cd ..
    pause
    exit /b 1
)

echo.
echo Building project with Ninja...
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
        echo Binary file: build\aquaponics.bin
        for %%A in ("build\aquaponics.bin") do echo Size: %%~zA bytes
        echo.
    )
    if exist "build\bootloader\bootloader.bin" (
        echo Bootloader: build\bootloader\bootloader.bin
    )
    if exist "build\partition_table\partition-table.bin" (
        echo Partition table: build\partition_table\partition-table.bin
    )
    echo.
) else (
    echo.
    echo ========================================
    echo Build failed!
    echo ========================================
    echo.
    cd ..
)

pause

