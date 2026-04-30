# Build Script for MCQ Solver - Creates standalone EXE
# Run this to build: .\build_exe.ps1

Write-Host "`n================================" -ForegroundColor Cyan
Write-Host "MCQ Solver - EXE Builder" -ForegroundColor Cyan
Write-Host "================================`n" -ForegroundColor Cyan

# Step 1: Check Python
Write-Host "[1/5] Checking Python..." -ForegroundColor Yellow
try {
    $pythonVersion = python --version 2>&1
    Write-Host "  ✓ $pythonVersion" -ForegroundColor Green
} catch {
    Write-Host "  ✗ Python not found!" -ForegroundColor Red
    exit 1
}

# Step 2: Install dependencies
Write-Host "`n[2/5] Installing dependencies..." -ForegroundColor Yellow
pip install -q -r requirements.txt
if ($LASTEXITCODE -eq 0) {
    Write-Host "  ✓ Dependencies installed" -ForegroundColor Green
} else {
    Write-Host "  ✗ Failed to install dependencies" -ForegroundColor Red
    exit 1
}

# Step 3: Clean previous builds
Write-Host "`n[3/5] Cleaning previous builds..." -ForegroundColor Yellow
Remove-Item -Path "build" -Recurse -ErrorAction SilentlyContinue
Remove-Item -Path "dist" -Recurse -ErrorAction SilentlyContinue
Remove-Item -Path "*.spec" -ErrorAction SilentlyContinue
Write-Host "  ✓ Cleaned" -ForegroundColor Green

# Step 4: Build EXE
Write-Host "`n[4/5] Building EXE (this takes 2-3 minutes)..." -ForegroundColor Yellow
Write-Host "  Please wait..." -ForegroundColor Gray

$buildCommand = "pyinstaller --clean --onefile --windowed --name MCQ_Solver --hidden-import pynput.keyboard._win32 --hidden-import pynput.mouse._win32 --hidden-import PIL._tkinter_finder main.py"

Invoke-Expression $buildCommand | Out-Null

if ($LASTEXITCODE -eq 0) {
    Write-Host "  ✓ Build completed!" -ForegroundColor Green
} else {
    Write-Host "  ✗ Build failed!" -ForegroundColor Red
    exit 1
}

# Step 5: Show results
Write-Host "`n[5/5] Build Results:" -ForegroundColor Yellow

if (Test-Path "dist\MCQ_Solver.exe") {
    $exeFile = Get-Item "dist\MCQ_Solver.exe"
    $sizeMB = [math]::Round($exeFile.Length / 1MB, 2)
    
    Write-Host "`n================================" -ForegroundColor Green
    Write-Host "✓ SUCCESS!" -ForegroundColor Green
    Write-Host "================================" -ForegroundColor Green
    Write-Host "`nLocation: dist\MCQ_Solver.exe" -ForegroundColor White
    Write-Host "Size: $sizeMB MB" -ForegroundColor White
    Write-Host "`nFeatures included:" -ForegroundColor Cyan
    Write-Host "  ✓ Triple-click detection" -ForegroundColor White
    Write-Host "  ✓ F9 toggle scanning" -ForegroundColor White
    Write-Host "  ✓ ESC to cancel" -ForegroundColor White
    Write-Host "  ✓ OCR text extraction" -ForegroundColor White
    Write-Host "  ✓ Gemini AI analysis" -ForegroundColor White
    Write-Host "  ✓ Red text answer display" -ForegroundColor White
    Write-Host "`nReady to use!" -ForegroundColor Green
    Write-Host "`nRun: .\dist\MCQ_Solver.exe" -ForegroundColor Yellow
    
    # Ask to run
    Write-Host ""
    $response = Read-Host "Start the application now? (Y/N)"
    if ($response -eq "Y" -or $response -eq "y") {
        Write-Host "`nLaunching MCQ Solver..." -ForegroundColor Cyan
        Start-Process "dist\MCQ_Solver.exe"
    }
} else {
    Write-Host "  ✗ EXE not found!" -ForegroundColor Red
    exit 1
}
