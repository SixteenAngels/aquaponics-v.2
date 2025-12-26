# Building the Aquaponics Firmware

## Prerequisites

1. **Install ESP-IDF** (if not already installed)
   - Download from: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/
   - Follow the Windows installation guide
   - Recommended version: ESP-IDF v4.4 or later

2. **Set up ESP-IDF Environment**
   - Open ESP-IDF Command Prompt (installed with ESP-IDF)
   - Or run: `. $env:IDF_PATH\export.ps1` in PowerShell

## Building the Project

### Method 1: Using ESP-IDF Command Prompt (Recommended)

1. Open **ESP-IDF Command Prompt** (from Start Menu)
2. Navigate to project directory:
   ```cmd
   cd C:\Users\Donfrass\Desktop\aquaponics
   ```
3. Build the project:
   ```cmd
   idf.py build
   ```

### Method 2: Using PowerShell

1. Open PowerShell
2. Set up ESP-IDF environment:
   ```powershell
   . $env:IDF_PATH\export.ps1
   ```
3. Navigate to project:
   ```powershell
   cd C:\Users\Donfrass\Desktop\aquaponics
   ```
4. Build:
   ```powershell
   idf.py build
   ```

### Method 3: Using Build Script

1. Double-click `build.bat` in the project root
2. Or run from command prompt:
   ```cmd
   build.bat
   ```

## Build Output

After successful build, binary files will be in:
- `build/aquaponics.bin` - Main application binary
- `build/bootloader/bootloader.bin` - Bootloader
- `build/partition_table/partition-table.bin` - Partition table

## Flashing the Device

### Flash firmware:
```cmd
idf.py flash
```

### Flash and monitor:
```cmd
idf.py flash monitor
```

### Flash with specific port:
```cmd
idf.py -p COM3 flash monitor
```

## Troubleshooting

### Error: "idf.py not found"
- **Solution**: ESP-IDF environment not set up. Run `. $env:IDF_PATH\export.ps1` or use ESP-IDF Command Prompt.

### Error: "CMake not found"
- **Solution**: Install CMake (usually included with ESP-IDF installer).

### Error: "Python not found"
- **Solution**: Install Python 3.8+ (usually included with ESP-IDF installer).

### Build errors related to components
- **Solution**: Ensure all component CMakeLists.txt files are correct and all dependencies are listed in REQUIRES.

## Project Structure

```
aquaponics/
├── build/              # Build output (generated)
├── main/               # Main application
├── components/         # Custom components
│   ├── sensors/        # Sensor drivers
│   ├── actuators/      # Actuator drivers
│   ├── control/        # Control logic
│   ├── network/        # Network components
│   ├── storage/        # Storage components
│   └── system/         # System components
├── ui/                 # Web interface files
├── CMakeLists.txt      # Root CMake file
├── partitions.csv      # Partition table
└── sdkconfig.defaults  # Default configuration
```

## Configuration

Before building, you can configure the project:
```cmd
idf.py menuconfig
```

Key configurations:
- WiFi settings
- Sensor calibration
- Pin mappings
- Task priorities

## Quick Build Commands

```cmd
# Clean build
idf.py fullclean
idf.py build

# Build with verbose output
idf.py build -v

# Build and flash
idf.py build flash

# Build, flash, and monitor
idf.py build flash monitor
```

