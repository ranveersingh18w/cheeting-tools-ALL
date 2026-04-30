@echo off
REM ULTRA-FAST incremental build - only recompiles changed files

setlocal enabledelayedexpansion

where cl.exe >nul 2>&1
if %errorlevel% neq 0 (
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul
    ) else if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" (
        call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul
    )
)

if not exist "build" mkdir build

REM Remove old main.obj if it exists (to avoid conflicts)
if exist "build\main.obj" del "build\main.obj"
if exist "build\main_ui_temp.obj" del "build\main_ui_temp.obj"

REM Fast incremental compile (only changed files, excluding main.cpp and temp files)
cl /O2 /MP /nologo /EHsc /std:c++17 /I"include" /DUNICODE /D_UNICODE /Fo"build\\" /c ^\n    src\answer_overlay.cpp ^\n    src\api_client.cpp ^\n    src\base64.cpp ^\n    src\config.cpp ^\n    src\hotkey_manager.cpp ^\n    src\input_hook.cpp ^\n    src\json_helper.cpp ^\n    src\main_ui.cpp ^\n    src\ocr_processor.cpp ^\n    src\screen_capture.cpp ^\n    src\screen_selector.cpp ^\n    src\settings.cpp ^\n    src\snip_overlay.cpp

REM Fast link
link /SUBSYSTEM:WINDOWS /NOLOGO /OUT:"build\mcq_ai_gui.exe" build\*.obj user32.lib gdi32.lib shell32.lib ole32.lib comctl32.lib comdlg32.lib advapi32.lib winhttp.lib gdiplus.lib

if %errorlevel% equ 0 (
    echo Build SUCCESS!
    copy /Y "build\mcq_ai_gui.exe" "mcq_ai_gui.exe" >nul 2>&1
) else (
    echo Build FAILED!
)
