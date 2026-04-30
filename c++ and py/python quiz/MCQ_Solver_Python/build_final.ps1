# Build Script for MCQ Solver
# Run this to create the standalone EXE

Write-Host "================================" -ForegroundColor Cyan
Write-Host "MCQ Solver - Build Script" -ForegroundColor Cyan
Write-Host "================================" -ForegroundColor Cyan
Write-Host ""

# Check if Python is installed
Write-Host "Checking Python installation..." -ForegroundColor Yellow
try {
    $pythonVersion = python --version
    Write-Host "Success: Found $pythonVersion" -ForegroundColor Green
} catch {
    Write-Host "Error: Python not found! Please install Python 3.8+" -ForegroundColor Red
    exit 1
}

# Install dependencies
Write-Host ""
Write-Host "Installing dependencies..." -ForegroundColor Yellow
pip install -r requirements.txt

if ($LASTEXITCODE -ne 0) {
    Write-Host "Error: Failed to install dependencies!" -ForegroundColor Red
    exit 1
}
Write-Host "Success: Dependencies installed" -ForegroundColor Green

# Clean previous builds
Write-Host ""
Write-Host "Cleaning previous builds..." -ForegroundColor Yellow
if (Test-Path "dist") {
    Remove-Item -Recurse -Force "dist"
}
if (Test-Path "build") {
    Remove-Item -Recurse -Force "build"
}
if (Test-Path "MCQ_Solver.spec") {
    Remove-Item -Force "MCQ_Solver.spec"
}
Write-Host "Success: Cleaned previous builds" -ForegroundColor Green

# Build the executable
Write-Host ""
Write-Host "Building executable..." -ForegroundColor Yellow
Write-Host "This may take 2-3 minutes..." -ForegroundColor Gray

pyinstaller --onefile --windowed --name "MCQ_Solver" --hidden-import "pynput.keyboard._win32" --hidden-import "pynput.mouse._win32" --hidden-import "PIL._tkinter_finder" main.py

if ($LASTEXITCODE -ne 0) {
    Write-Host "Error: Build failed!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "================================" -ForegroundColor Green
Write-Host "Build completed successfully!" -ForegroundColor Green
Write-Host "================================" -ForegroundColor Green
Write-Host ""

# Check if EXE exists
if (Test-Path "dist\MCQ_Solver.exe") {
    $exeSize = (Get-Item "dist\MCQ_Solver.exe").Length / 1MB
    Write-Host "Your executable is located at:" -ForegroundColor Cyan
    Write-Host "  dist\MCQ_Solver.exe" -ForegroundColor White
    Write-Host ""
    Write-Host "File size: $([math]::Round($exeSize, 2)) MB" -ForegroundColor Yellow
    Write-Host ""
    Write-Host "You can now:" -ForegroundColor Cyan
    Write-Host "  1. Run dist\MCQ_Solver.exe" -ForegroundColor White
    Write-Host "  2. Copy it to any Windows PC" -ForegroundColor White
    Write-Host "  3. No Python installation needed!" -ForegroundColor White
    Write-Host ""
    
    # Ask if user wants to run the exe
    $response = Read-Host "Do you want to run the application now? (Y/N)"
    if ($response -eq "Y" -or $response -eq "y") {
        Write-Host "Starting MCQ Solver..." -ForegroundColor Cyan
        Start-Process "dist\MCQ_Solver.exe"
    }
} else {
    Write-Host "Error: EXE not found!" -ForegroundColor Red
    Write-Host "Check the error messages above." -ForegroundColor Red
}
