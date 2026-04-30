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
    Write-Host "✓ Found: $pythonVersion" -ForegroundColor Green
} catch {
    Write-Host "✗ Python not found! Please install Python 3.8+" -ForegroundColor Red
    exit 1
}

# Install dependencies
Write-Host ""
Write-Host "Installing dependencies..." -ForegroundColor Yellow
pip install -r requirements.txt

if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ Failed to install dependencies!" -ForegroundColor Red
    exit 1
}
Write-Host "✓ Dependencies installed successfully" -ForegroundColor Green

# Clean previous builds
Write-Host ""
Write-Host "Cleaning previous builds..." -ForegroundColor Yellow
Remove-Item -Path "build" -Recurse -ErrorAction SilentlyContinue
Remove-Item -Path "dist" -Recurse -ErrorAction SilentlyContinue
Remove-Item -Path "*.spec" -ErrorAction SilentlyContinue
Write-Host "✓ Cleaned" -ForegroundColor Green

# Build the executable
Write-Host ""
Write-Host "Building executable..." -ForegroundColor Yellow
Write-Host "This may take 2-3 minutes..." -ForegroundColor Gray
Write-Host ""

# Build without settings.json (it will be created on first run)
pyinstaller --clean --onefile --windowed --name "MCQ_Solver" `
    --hidden-import "pynput.keyboard._win32" `
    --hidden-import "pynput.mouse._win32" `
    --hidden-import "PIL._tkinter_finder" `
    main.py

if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ Build failed!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "================================" -ForegroundColor Green
Write-Host "✓ Build completed successfully!" -ForegroundColor Green
Write-Host "================================" -ForegroundColor Green
Write-Host ""
Write-Host "Your executable is located at:" -ForegroundColor Cyan
Write-Host "  dist\MCQ_Solver.exe" -ForegroundColor White
Write-Host ""
Write-Host "File size:" -ForegroundColor Cyan
$exeFile = Get-Item "dist\MCQ_Solver.exe"
$sizeMB = [math]::Round($exeFile.Length / 1MB, 2)
Write-Host "  $sizeMB MB" -ForegroundColor White
Write-Host ""
Write-Host "You can now:" -ForegroundColor Yellow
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
