@echo off
setlocal enabledelayedexpansion

echo ========================================
echo Fast C++ Compilation Script
echo ========================================

REM Check if Visual Studio Developer Command Prompt is set up
where cl.exe >nul 2>&1
if %errorlevel% neq 0 (
    echo Setting up Visual Studio environment...
    
    REM Try common VS paths
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
    ) else if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" (
        call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat" x64
    ) else (
        echo ERROR: Visual Studio not found. Please run this from a Developer Command Prompt.
        pause
        exit /b 1
    )
)

REM Create build directory if it doesn't exist
if not exist "build" mkdir build

echo.
echo Compiling source files with optimizations...
echo.

REM Compiler flags for FAST compilation
REM /O2 = maximize speed
REM /GL = whole program optimization
REM /MP = multi-processor compilation (PARALLEL BUILD)
REM /nologo = suppress startup banner
REM /EHsc = exception handling
REM /std:c++17 = C++17 standard
set CFLAGS=/O2 /GL /MP /nologo /EHsc /std:c++17 /I"include" /DUNICODE /D_UNICODE

REM Linker flags for fast linking
REM /LTCG = Link-time code generation
REM /SUBSYSTEM:WINDOWS = GUI application (no console)
set LFLAGS=/LTCG /SUBSYSTEM:WINDOWS /NOLOGO

REM Libraries (added msimg32.lib for Nuklear GDI backend)
set LIBS=user32.lib gdi32.lib shell32.lib ole32.lib comctl32.lib comdlg32.lib advapi32.lib winhttp.lib gdiplus.lib msimg32.lib

REM Compile all source files in parallel (using Nuklear UI - main_ui_nuklear.cpp)
cl %CFLAGS% /Fo"build\\" /c ^
    src\answer_overlay.cpp ^
    src\api_client.cpp ^
    src\base64.cpp ^
    src\config.cpp ^
    src\hotkey_manager.cpp ^
    src\input_hook.cpp ^
    src\json_helper.cpp ^
    src\main_ui_nuklear.cpp ^
    src\ocr_processor.cpp ^
    src\screen_capture.cpp ^
    src\screen_selector.cpp ^
    src\settings.cpp ^
    src\snip_overlay.cpp

if %errorlevel% neq 0 (
    echo.
    echo ERROR: Compilation failed!
    pause
    exit /b 1
)

echo.
echo Linking executable...
echo.

REM Link
link %LFLAGS% /OUT:"build\mcq_ai_gui.exe" build\*.obj %LIBS%

if %errorlevel% neq 0 (
    echo.
    echo ERROR: Linking failed!
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build SUCCESS! Executable: build\mcq_ai_gui.exe
echo ========================================
echo.

REM Copy to root if needed
if exist "build\mcq_ai_gui.exe" (
    copy /Y "build\mcq_ai_gui.exe" "mcq_ai_gui.exe" >nul
    echo Copied to: mcq_ai_gui.exe
)

echo.
echo Build completed in optimized mode!
pause
