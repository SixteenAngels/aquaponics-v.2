# Build script that sets up ESP-IDF and builds the project

$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "ESP32 Aquaponics - Building Firmware" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Set up ESP-IDF environment
Write-Host "Setting up ESP-IDF environment..." -ForegroundColor Yellow
& C:\esp\esp-idf\export.ps1 | Out-Null

Write-Host "ESP-IDF Version: $env:ESP_IDF_VERSION" -ForegroundColor Green
Write-Host "IDF_PATH: $env:IDF_PATH" -ForegroundColor Green
Write-Host ""

# Change to project directory
Set-Location "C:\Users\Donfrass\Desktop\aquaponics"

Write-Host "Building project..." -ForegroundColor Yellow
Write-Host ""

# Build the project
idf.py build

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Green
    Write-Host "Build successful!" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Green
    Write-Host ""
    Write-Host "Binary files created:" -ForegroundColor Cyan
    Write-Host "  build\aquaponics.bin" -ForegroundColor White
    Write-Host "  build\bootloader\bootloader.bin" -ForegroundColor White
    Write-Host "  build\partition_table\partition-table.bin" -ForegroundColor White
    Write-Host ""
} else {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Red
    Write-Host "Build failed!" -ForegroundColor Red
    Write-Host "========================================" -ForegroundColor Red
    Write-Host ""
    exit 1
}

