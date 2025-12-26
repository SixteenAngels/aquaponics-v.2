# How to Build the Aquaponics Firmware

## ✅ ESP-IDF is Installed!

ESP-IDF v5.1 is installed at: `C:\esp\esp-idf`

## 🚀 Quick Build Instructions

### Method 1: Use ESP-IDF Command Prompt (RECOMMENDED)

1. **Open ESP-IDF Command Prompt**
   - Press `Windows Key`
   - Type: `ESP-IDF 5.1 CMD`
   - Click on "ESP-IDF 5.1 CMD" from the search results

2. **Navigate to project:**
   ```cmd
   cd C:\Users\Donfrass\Desktop\aquaponics
   ```

3. **Build the project:**
   ```cmd
   idf.py build
   ```

4. **After successful build, binary files will be in:**
   - `build\aquaponics.bin` - Main firmware
   - `build\bootloader\bootloader.bin` - Bootloader
   - `build\partition_table\partition-table.bin` - Partition table

### Method 2: Use Visual Studio Code

1. Open the project folder in VS Code
2. Press `Ctrl+Shift+P`
3. Type: `ESP-IDF: Set ESP-IDF Path`
4. Enter: `C:\esp\esp-idf`
5. Press `Ctrl+Shift+P` again
6. Type: `ESP-IDF: Build your project`

### Method 3: Manual Command (if ESP-IDF Command Prompt doesn't work)

1. Open **Command Prompt** (not PowerShell)
2. Run:
   ```cmd
   cd C:\esp\esp-idf
   export.bat
   cd C:\Users\Donfrass\Desktop\aquaponics
   idf.py build
   ```

## 📦 Build Output

After successful build, you'll find:

```
build/
├── aquaponics.bin          # Main application binary
├── bootloader/
│   └── bootloader.bin      # Bootloader binary
└── partition_table/
    └── partition-table.bin # Partition table
```

## 🔧 Flashing the Device

After building, flash to ESP32:

```cmd
idf.py flash
```

Or flash and monitor:

```cmd
idf.py flash monitor
```

## ⚠️ Troubleshooting

### "Please use idf.py only in an ESP-IDF shell environment"
- **Solution**: Use ESP-IDF Command Prompt (Method 1 above)

### "idf.py not found"
- **Solution**: Make sure you're in ESP-IDF Command Prompt or have run `export.bat`

### Build errors
- Check that all components are properly configured
- Verify CMakeLists.txt files are correct
- Check for missing dependencies

## 📝 Notes

- ESP-IDF Version: 5.1
- Python Environment: `C:\Espressif\python_env\idf5.1_py3.14_env`
- Project uses ESP-IDF (not Arduino)

## 🎯 Next Steps

1. Build the firmware using Method 1 above
2. Connect ESP32 via USB
3. Flash using: `idf.py flash monitor`
4. Monitor serial output to see system logs

