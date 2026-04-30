# Extension Diagnostic Script
Write-Host "`n==================================" -ForegroundColor Cyan
Write-Host "MCQ Screenshot AI - Diagnostics" -ForegroundColor Cyan
Write-Host "==================================`n" -ForegroundColor Cyan

$extensionPath = "c:\Users\Administrator\Desktop\extention 2"
Set-Location $extensionPath

# Check 1: Files exist
Write-Host "1. Checking Required Files..." -ForegroundColor Yellow
$requiredFiles = @(
    "manifest.json",
    "popup.html",
    "popup.js",
    "background.js",
    "icon16.png",
    "icon48.png",
    "icon128.png"
)

$allFilesExist = $true
foreach ($file in $requiredFiles) {
    if (Test-Path $file) {
        Write-Host "   OK $file" -ForegroundColor Green
    } else {
        Write-Host "   MISSING $file" -ForegroundColor Red
        $allFilesExist = $false
    }
}

# Check 2: File sizes
Write-Host "`n2. Checking File Sizes..." -ForegroundColor Yellow
Get-ChildItem *.js, *.json, *.html | ForEach-Object {
    $size = $_.Length
    if ($size -eq 0) {
        Write-Host "   EMPTY $($_.Name)" -ForegroundColor Red
    } else {
        Write-Host "   OK $($_.Name) - $size bytes" -ForegroundColor Green
    }
}

# Check 3: JSON validity
Write-Host "`n3. Checking manifest.json..." -ForegroundColor Yellow
try {
    $manifest = Get-Content manifest.json -Raw | ConvertFrom-Json
    Write-Host "   OK Valid JSON" -ForegroundColor Green
    Write-Host "   OK Name: $($manifest.name)" -ForegroundColor Green
    Write-Host "   OK Version: $($manifest.version)" -ForegroundColor Green
    
    # Check permissions
    $hasStorage = $manifest.permissions -contains "storage"
    if ($hasStorage) {
        Write-Host "   OK Storage permission present" -ForegroundColor Green
    } else {
        Write-Host "   ERROR Storage permission MISSING" -ForegroundColor Red
    }
} catch {
    Write-Host "   ERROR Invalid JSON" -ForegroundColor Red
}

# Summary
Write-Host "`n==================================`n" -ForegroundColor Cyan
if ($allFilesExist) {
    Write-Host "All files present" -ForegroundColor Green
} else {
    Write-Host "Some files are missing" -ForegroundColor Red
}

Write-Host "`nNext Steps:" -ForegroundColor Cyan
Write-Host "1. Open Edge browser"
Write-Host "2. Go to edge://extensions/"
Write-Host "3. Turn ON Developer mode"
Write-Host "4. Click Load unpacked"
Write-Host "5. Select folder: $extensionPath"
Write-Host "6. Click REFRESH icon if already loaded"
Write-Host "7. Open test-page.html to test"
Write-Host "`n==================================`n" -ForegroundColor Cyan
