# ESP-IDF Aquaponics Build Script for PowerShell

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "ESP32 Aquaponics System - Build Script" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Check if ESP-IDF is set up
if (-not $env:IDF_PATH) {
    Write-Host "ERROR: ESP-IDF environment not set up!" -ForegroundColor Red
    Write-Host ""
    Write-Host "Please run ESP-IDF setup first:" -ForegroundColor Yellow
    Write-Host "  1. Install ESP-IDF (if not installed)"
    Write-Host "  2. Run: . `$env:IDF_PATH\export.ps1"
    Write-Host "  3. Or use ESP-IDF Command Prompt"
    Write-Host ""
    Read-Host "Press Enter to exit"
    exit 1
}

Write-Host "ESP-IDF Path: $env:IDF_PATH" -ForegroundColor Green
Write-Host ""

# Change to project directory
Set-Location $PSScriptRoot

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
    Write-Host "Binary files location:" -ForegroundColor Cyan
    Write-Host "  build\aquaponics.bin"
    Write-Host "  build\bootloader\bootloader.bin"
    Write-Host "  build\partition_table\partition-table.bin"
    Write-Host ""
    Write-Host "To flash the device:" -ForegroundColor Cyan
    Write-Host "  idf.py flash"
    Write-Host ""
    Write-Host "To flash and monitor:" -ForegroundColor Cyan
    Write-Host "  idf.py flash monitor"
    Write-Host ""
} else {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Red
    Write-Host "Build failed!" -ForegroundColor Red
    Write-Host "========================================" -ForegroundColor Red
    Write-Host ""
}

Read-Host "Press Enter to exit"

