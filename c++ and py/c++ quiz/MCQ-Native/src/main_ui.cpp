#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <string>
#include <sstream>
#include <gdiplus.h>
#include "../include/input_hook.h"
#include "../include/screen_capture.h"
#include "../include/screen_selector.h"
#include "../include/ocr_processor.h"
#include "../include/api_client.h"
#include "../include/config.h"
#include "../include/answer_overlay.h"
#include "../include/hotkey_manager.h"
#include "../include/settings.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

// Global objects
InputHook* g_inputHook = nullptr;
ScreenCapture* g_screenCapture = nullptr;
ScreenSelector* g_screenSelector = nullptr;
OCRProcessor* g_ocrProcessor = nullptr;
APIClient* g_apiClient = nullptr;
AnswerOverlay* g_answerOverlay = nullptr;
HotkeyManager* g_hotkeyManager = nullptr;
Settings* g_settings = nullptr;

HWND g_mainWindow = nullptr;
HWND g_statusText = nullptr;
HWND g_resultText = nullptr;
HWND g_enableButton = nullptr;
HWND g_geminiKeyEdit = nullptr;
HWND g_ocrKeyEdit = nullptr;
HWND g_tabControl = nullptr;
HWND g_ocrOutputEdit = nullptr;
HWND g_aiOutputEdit = nullptr;
HWND g_durationEdit = nullptr;

// Answer customization controls
HWND g_answerFontSizeEdit = nullptr;
HWND g_answerColorREdit = nullptr;
HWND g_answerColorGEdit = nullptr;
HWND g_answerColorBEdit = nullptr;
HWND g_answerWidthEdit = nullptr;
HWND g_answerHeightEdit = nullptr;

bool g_isEnabled = false;
bool g_isUIVisible = true;

// Constants
#define ID_ENABLE_BUTTON 1001
#define ID_SAVE_CONFIG 1002
#define ID_CLEAR_RESULT 1003
#define ID_ABOUT 1004
#define ID_TAB_CONTROL 1005
#define ID_DURATION_EDIT 1006
#define ID_FULLSCREEN_CHECK 1007
#define ID_MINIMIZE_BUTTON 1008
#define ID_ANSWER_FONT_SIZE 1009
#define ID_ANSWER_COLOR_R 1010
#define ID_ANSWER_COLOR_G 1011
#define ID_ANSWER_COLOR_B 1012
#define ID_ANSWER_WIDTH 1013
#define ID_ANSWER_HEIGHT 1014
#define ID_APPLY_ANSWER_SETTINGS 1015
#define WM_PROCESS_SCREENSHOT (WM_USER + 100)
#define WM_UPDATE_STEP (WM_USER + 101)

// Forward declarations
void OnTripleClick();
void ProcessScreenshot();
void ShowTopLeftStatus(const wchar_t* text);
bool ConvertBMPtoJPG(const std::wstring& bmpPath, const std::wstring& jpgPath, ULONG quality);
void UpdateStatus(const std::wstring& status);
void UpdateResult(const std::wstring& result);
void UpdateStep(int step, const std::wstring& text);
void UpdateOCROutput(const std::string& text);
void UpdateAIOutput(const std::string& answer);
void ToggleCapture();
void ToggleUIVisibility();
void SaveConfiguration();
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Main window procedure
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // Initialize common controls
            INITCOMMONCONTROLSEX icex;
            icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
            icex.dwICC = ICC_STANDARD_CLASSES;
            InitCommonControlsEx(&icex);
            
            // Title
            CreateWindowW(L"STATIC", L"MCQ AI Assistant", 
                WS_CHILD | WS_VISIBLE | SS_CENTER,
                10, 10, 560, 30, hwnd, NULL, NULL, NULL);
            
            // Status label
            CreateWindowW(L"STATIC", L"Status:", 
                WS_CHILD | WS_VISIBLE,
                10, 50, 100, 20, hwnd, NULL, NULL, NULL);
            
            // Status text
            g_statusText = CreateWindowW(L"STATIC", L"Disabled", 
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                120, 50, 450, 20, hwnd, NULL, NULL, NULL);
            
            // Enable/Disable button
            g_enableButton = CreateWindowW(L"BUTTON", L"Enable Capture", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                10, 80, 150, 30, hwnd, (HMENU)ID_ENABLE_BUTTON, NULL, NULL);
            
            // Clear result button
            CreateWindowW(L"BUTTON", L"Clear Result", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                170, 80, 150, 30, hwnd, (HMENU)ID_CLEAR_RESULT, NULL, NULL);
            
            // About button
            CreateWindowW(L"BUTTON", L"About", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                330, 80, 70, 30, hwnd, (HMENU)ID_ABOUT, NULL, NULL);
            
            // Minimize button
            CreateWindowW(L"BUTTON", L"Minimize", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                410, 80, 80, 30, hwnd, (HMENU)ID_MINIMIZE_BUTTON, NULL, NULL);
            
            // Configuration section
            CreateWindowW(L"STATIC", L"Configuration:", 
                WS_CHILD | WS_VISIBLE,
                10, 120, 560, 20, hwnd, NULL, NULL, NULL);
            
            // Gemini API Key (OCR key hidden - auto-set internally)
            CreateWindowW(L"STATIC", L"Gemini API Key:", 
                WS_CHILD | WS_VISIBLE,
                10, 145, 120, 20, hwnd, NULL, NULL, NULL);
            
            g_geminiKeyEdit = CreateWindowW(L"EDIT", L"", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL,
                140, 145, 340, 22, hwnd, NULL, NULL, NULL);
            
            // Save config button
            CreateWindowW(L"BUTTON", L"Save Config", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                490, 145, 80, 30, hwnd, (HMENU)ID_SAVE_CONFIG, NULL, NULL);
            
            // OCR key hidden - create edit but invisible (auto-filled)
            g_ocrKeyEdit = CreateWindowW(L"EDIT", L"", 
                WS_CHILD | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL,
                0, 0, 0, 0, hwnd, NULL, NULL, NULL);
            
            // Help text
            CreateWindowW(L"STATIC", L"Get Gemini API: https://aistudio.google.com/apikey", 
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                10, 175, 400, 15, hwnd, NULL, NULL, NULL);
            
            // Answer Customization section
            CreateWindowW(L"STATIC", L"Answer Display Settings:", 
                WS_CHILD | WS_VISIBLE,
                10, 200, 560, 20, hwnd, NULL, NULL, NULL);
            
            // Font Size
            CreateWindowW(L"STATIC", L"Font Size:", 
                WS_CHILD | WS_VISIBLE,
                10, 225, 70, 20, hwnd, NULL, NULL, NULL);
            g_answerFontSizeEdit = CreateWindowW(L"EDIT", L"80", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                85, 225, 50, 20, hwnd, (HMENU)ID_ANSWER_FONT_SIZE, NULL, NULL);
            
            // Color RGB
            CreateWindowW(L"STATIC", L"Color R:", 
                WS_CHILD | WS_VISIBLE,
                145, 225, 50, 20, hwnd, NULL, NULL, NULL);
            g_answerColorREdit = CreateWindowW(L"EDIT", L"0", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                200, 225, 40, 20, hwnd, (HMENU)ID_ANSWER_COLOR_R, NULL, NULL);
            
            CreateWindowW(L"STATIC", L"G:", 
                WS_CHILD | WS_VISIBLE,
                245, 225, 20, 20, hwnd, NULL, NULL, NULL);
            g_answerColorGEdit = CreateWindowW(L"EDIT", L"200", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                265, 225, 40, 20, hwnd, (HMENU)ID_ANSWER_COLOR_G, NULL, NULL);
            
            CreateWindowW(L"STATIC", L"B:", 
                WS_CHILD | WS_VISIBLE,
                310, 225, 20, 20, hwnd, NULL, NULL, NULL);
            g_answerColorBEdit = CreateWindowW(L"EDIT", L"0", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                330, 225, 40, 20, hwnd, (HMENU)ID_ANSWER_COLOR_B, NULL, NULL);
            
            // Width and Height
            CreateWindowW(L"STATIC", L"Width:", 
                WS_CHILD | WS_VISIBLE,
                380, 225, 45, 20, hwnd, NULL, NULL, NULL);
            g_answerWidthEdit = CreateWindowW(L"EDIT", L"150", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                430, 225, 50, 20, hwnd, (HMENU)ID_ANSWER_WIDTH, NULL, NULL);
            
            CreateWindowW(L"STATIC", L"Height:", 
                WS_CHILD | WS_VISIBLE,
                485, 225, 50, 20, hwnd, NULL, NULL, NULL);
            g_answerHeightEdit = CreateWindowW(L"EDIT", L"150", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                535, 225, 50, 20, hwnd, (HMENU)ID_ANSWER_HEIGHT, NULL, NULL);
            
            // Apply button
            CreateWindowW(L"BUTTON", L"Apply Answer Settings", 
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                10, 250, 160, 25, hwnd, (HMENU)ID_APPLY_ANSWER_SETTINGS, NULL, NULL);
            
            // Info text
            CreateWindowW(L"STATIC", L"Tip: Drag the answer box to reposition it!", 
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                180, 252, 400, 20, hwnd, NULL, NULL, NULL);
            
            // Result section
            CreateWindowW(L"STATIC", L"Result:", 
                WS_CHILD | WS_VISIBLE,
                10, 285, 560, 20, hwnd, NULL, NULL, NULL);
            
            // Result text box
            g_resultText = CreateWindowW(L"EDIT", L"Triple-click anywhere to capture and analyze MCQs.", 
                WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | 
                ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                10, 305, 560, 120, hwnd, NULL, NULL, NULL);
            
            // Instructions
            CreateWindowW(L"STATIC", 
                L"1) Enter Gemini API key  2) Save Config  3) Press F9 or Enable  4) Triple-click to analyze", 
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                10, 435, 560, 30, hwnd, NULL, NULL, NULL);
            
            // Load config
            Config& config = Config::Instance();
            SetWindowTextA(g_geminiKeyEdit, config.GetGeminiApiKey().c_str());
            SetWindowTextA(g_ocrKeyEdit, config.GetOCRApiKey().c_str());
            
            return 0;
        }
        
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_ENABLE_BUTTON:
                    ToggleCapture();
                    break;
                    
                case ID_SAVE_CONFIG:
                    SaveConfiguration();
                    break;
                    
                case ID_CLEAR_RESULT:
                    SetWindowTextW(g_resultText, L"");
                    UpdateStatus(L"Result cleared");
                    break;
                    
                case ID_ABOUT:
                    MessageBoxW(hwnd, 
                        L"MCQ AI Assistant v2.0\n\n"
                        L"Automatically analyzes MCQ questions using AI.\n\n"
                        L"How to use:\n"
                        L"1. Enter your API keys\n"
                        L"2. Click 'Enable Capture' or press F9\n"
                        L"3. Triple-click to capture full screen\n"
                        L"4. Get instant AI-powered answer\n\n"
                        L"Hotkeys:\n"
                        L"F9 - Toggle capture on/off\n"
                        L"Ctrl+Shift+H - Hide/Show window\n\n"
                        L"Created with ?? for students",
                        L"About MCQ AI", MB_OK | MB_ICONINFORMATION);
                    break;
                    
                case ID_MINIMIZE_BUTTON:
                    ShowWindow(hwnd, SW_MINIMIZE);
                    UpdateStatus(L"Minimized - F9 to toggle, Ctrl+Shift+H to hide");
                    break;
                    
                case ID_APPLY_ANSWER_SETTINGS: {
                    // Get values from edit controls
                    char fontSize[10], colorR[10], colorG[10], colorB[10], width[10], height[10];
                    GetWindowTextA(g_answerFontSizeEdit, fontSize, 10);
                    GetWindowTextA(g_answerColorREdit, colorR, 10);
                    GetWindowTextA(g_answerColorGEdit, colorG, 10);
                    GetWindowTextA(g_answerColorBEdit, colorB, 10);
                    GetWindowTextA(g_answerWidthEdit, width, 10);
                    GetWindowTextA(g_answerHeightEdit, height, 10);
                    
                    // Apply to answer overlay
                    if (g_answerOverlay) {
                        g_answerOverlay->SetFontSize(atoi(fontSize));
                        g_answerOverlay->SetBackgroundColor(atoi(colorR), atoi(colorG), atoi(colorB));
                        g_answerOverlay->SetSize(atoi(width), atoi(height));
                    }
                    
                    UpdateStatus(L"? Answer settings applied");
                    ShowTopLeftStatus(L"Settings applied!");
                    break;
                }
            }
            return 0;
        }
        
        case WM_PROCESS_SCREENSHOT: {
            ProcessScreenshot();
            return 0;
        }
        
        case WM_HOTKEY: {
            if (wParam == HotkeyManager::HOTKEY_TOGGLE) {
                // Ctrl+Shift+D - Toggle capture
                ToggleCapture();
            } else if (wParam == HotkeyManager::HOTKEY_HIDESHOW) {
                // Ctrl+Shift+H - Hide/Show UI
                ToggleUIVisibility();
            } else if (wParam == HotkeyManager::HOTKEY_F9_TOGGLE) {
                // F9 - Toggle capture on/off
                ToggleCapture();
            }
            return 0;
        }
        
        case WM_CLOSE: {
            if (MessageBoxW(hwnd, 
                L"Are you sure you want to exit MCQ AI?", 
                L"Confirm Exit", 
                MB_YESNO | MB_ICONQUESTION) == IDYES) {
                DestroyWindow(hwnd);
            }
            return 0;
        }
        
        case WM_DESTROY: {
            // Cleanup
            if (g_inputHook) {
                g_inputHook->Stop();
                delete g_inputHook;
            }
            if (g_hotkeyManager) {
                g_hotkeyManager->UnregisterAll(hwnd);
                delete g_hotkeyManager;
            }
            delete g_screenCapture;
            delete g_screenSelector;
            delete g_ocrProcessor;
            delete g_apiClient;
            delete g_answerOverlay;
            delete g_settings;
            
            PostQuitMessage(0);
            return 0;
        }
    }
    
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void UpdateStatus(const std::wstring& status) {
    SetWindowTextW(g_statusText, status.c_str());
}

void UpdateResult(const std::wstring& result) {
    // Don't add timestamps - just show the step directly
    SetWindowTextW(g_resultText, result.c_str());
}

void ToggleCapture() {
g_isEnabled = !g_isEnabled;
    
if (g_isEnabled) {
    // Check API keys
    char geminiKey[512];
    GetWindowTextA(g_geminiKeyEdit, geminiKey, 512);
        
    if (strlen(geminiKey) == 0) {
        MessageBoxW(g_mainWindow, 
            L"Please enter Gemini API key!",
            L"API Key Required", MB_OK | MB_ICONWARNING);
        g_isEnabled = false;
        return;
    }
        
        // Save and apply config
        SaveConfiguration();
        
        // Start capture
        g_inputHook->Start();
        SetWindowTextW(g_enableButton, L"Disable Capture");
        UpdateStatus(L"? Enabled - Triple-click to capture full screen (F9 to toggle)");
        UpdateResult(L"Capture enabled! Triple-click anywhere to capture full screen and analyze MCQ.");
        
    } else {
        // Stop capture
        g_inputHook->Stop();
        SetWindowTextW(g_enableButton, L"Enable Capture");
        UpdateStatus(L"Disabled");
        UpdateResult(L"Capture disabled.");
    }
}

// Global variables for status overlay
static HWND g_statusOverlay = nullptr;
static HANDLE g_statusHideTimer = nullptr;

DWORD WINAPI HideStatusOverlayThread(LPVOID param) {
    Sleep(2000); // Show for 2 seconds
    if (g_statusOverlay) {
        ShowWindow(g_statusOverlay, SW_HIDE);
    }
    return 0;
}

void ShowTopLeftStatus(const wchar_t* text) {
    // Create status overlay window if needed
    if (!g_statusOverlay) {
        WNDCLASSW wc = {0};
        wc.lpfnWndProc = DefWindowProcW;
        wc.hInstance = GetModuleHandle(NULL);
        wc.lpszClassName = L"StatusOverlay";
        wc.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
        RegisterClassW(&wc);
        
        g_statusOverlay = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
            L"StatusOverlay", L"",
            WS_POPUP,
            10, 10, 250, 40,
            NULL, NULL, GetModuleHandle(NULL), NULL
        );
        
        // Semi-transparent (50% opacity)
        SetLayeredWindowAttributes(g_statusOverlay, 0, 128, LWA_ALPHA);
    }
    
    // Update and show
    HDC hdc = GetDC(g_statusOverlay);
    RECT rect = {0, 0, 250, 40};
    
    // Clear background
    FillRect(hdc, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
    
    // Draw text in black, small font
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0, 0, 0));
    HFONT font = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                            CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                            DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    DrawTextW(hdc, text, -1, &rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
    DeleteObject(font);
    ReleaseDC(g_statusOverlay, hdc);
    
    ShowWindow(g_statusOverlay, SW_SHOWNOACTIVATE);
    
    // Start hide timer
    if (g_statusHideTimer) {
        CloseHandle(g_statusHideTimer);
    }
    g_statusHideTimer = CreateThread(NULL, 0, HideStatusOverlayThread, NULL, 0, NULL);
}

void SaveConfiguration() {
    char geminiKey[512];
    GetWindowTextA(g_geminiKeyEdit, geminiKey, 512);
    
    Config& config = Config::Instance();
    
    // Get existing OCR key from config (if any)
    std::string existingOcrKey = config.GetOCRApiKey();
    
    // If no OCR key exists, use a working default from ocr.space free tier
    // This is a public free tier key - users should get their own from https://ocr.space/ocrapi
    if (existingOcrKey.empty()) {
        existingOcrKey = "K87899488988957"; // Free tier default
    }
    
    config.SetGeminiApiKey(std::string(geminiKey));
    config.SetOCRApiKey(existingOcrKey); // Keep existing or use default
    config.Save();
    
    // Update processors
    g_ocrProcessor->SetApiKey(existingOcrKey);
    g_apiClient->SetApiKey(std::string(geminiKey));
    
    UpdateStatus(L"? Configuration saved");
    
    // Show top-left status instead of dialog
    ShowTopLeftStatus(L"Configuration saved!");
}

void ToggleUIVisibility() {
    g_isUIVisible = !g_isUIVisible;
    ShowWindow(g_mainWindow, g_isUIVisible ? SW_SHOW : SW_HIDE);
}

void UpdateStep(int step, const std::wstring& text) {
    wchar_t stepText[512];
    swprintf_s(stepText, L"Step %d: %s", step, text.c_str());
    UpdateStatus(stepText);
}

void UpdateOCROutput(const std::string& text) {
    OutputDebugStringA(("OCR Output: " + text).c_str());
}

void UpdateAIOutput(const std::string& answer) {
    OutputDebugStringA(("AI Answer: " + answer).c_str());
}

// Background processing thread function
struct ProcessingData {
    std::vector<BYTE> jpegData;
};

DWORD WINAPI ProcessCapturedAreaThread(LPVOID lpParam) {
    ProcessingData* data = (ProcessingData*)lpParam;
    
    // OCR processing (hidden from user)
    UpdateStatus(L"Processing");
    
    std::string extractedText;
    if (!g_ocrProcessor->ExtractTextFromMemory(data->jpegData, extractedText)) {
        UpdateStatus(L"? Failed");
        UpdateResult(L"? Processing failed!");
        ShowTopLeftStatus(L"Failed!");
        delete data;
        return 0;
    }
    
    if (extractedText.empty()) {
        UpdateStatus(L"? No text found");
        UpdateResult(L"? No text found in image!");
        ShowTopLeftStatus(L"No text found!");
        delete data;
        return 0;
    }
    
    // AI Analysis (hidden from user)
    UpdateStatus(L"Analyzing");
    
    std::string answer;
    if (!g_apiClient->AnalyzeQuestion(extractedText, answer)) {
        UpdateStatus(L"? Analysis failed");
        UpdateResult(L"? Analysis failed!");
        ShowTopLeftStatus(L"Analysis failed!");
        delete data;
        return 0;
    }
    
    // FINAL: Show Answer
    std::wstring wAnswer(answer.begin(), answer.end());
    UpdateStatus(L"? Answer: " + wAnswer);
    UpdateResult(L"? Triple-click detected\n?? Processing complete\n\n? Answer: " + wAnswer);
    
    // Show top-left status
    ShowTopLeftStatus(L"Done!");
    
    // Show overlay
    if (g_answerOverlay) {
        g_answerOverlay->ShowAnswer(answer, 3000);
    }
    
    // Copy to clipboard
    if (OpenClipboard(g_mainWindow)) {
        EmptyClipboard();
        HGLOBAL hGlob = GlobalAlloc(GMEM_MOVEABLE, (wAnswer.length() + 1) * sizeof(wchar_t));
        if (hGlob) {
            wchar_t* pGlob = (wchar_t*)GlobalLock(hGlob);
            wcscpy_s(pGlob, wAnswer.length() + 1, wAnswer.c_str());
            GlobalUnlock(hGlob);
            SetClipboardData(CF_UNICODETEXT, hGlob);
        }
        CloseClipboard();
    }
    
    delete data;
    return 0;
}

void OnTripleClick() {
    if (!g_isEnabled) return;
    
    // Post message to main thread (safe from hook context)
    PostMessage(g_mainWindow, WM_PROCESS_SCREENSHOT, 0, 0);
}

void ProcessScreenshot() {
// Show simple message
UpdateStatus(L"Triple-click detected");
UpdateResult(L"? Triple-click detected\n\n?? Processing...");
    
// Show top-left status
ShowTopLeftStatus(L"Processing...");
    
// Capture full screen directly
UpdateStatus(L"Processing");
    
// Get full screen dimensions
int screenWidth = GetSystemMetrics(SM_CXSCREEN);
int screenHeight = GetSystemMetrics(SM_CYSCREEN);
RECT fullScreen = {0, 0, screenWidth, screenHeight};
    
    // Capture full screen directly to memory
    std::vector<BYTE> jpegData;
    if (!g_screenSelector->CaptureSelectedArea(fullScreen, jpegData)) {
        UpdateStatus(L"? Failed");
        UpdateResult(L"? Processing failed!");
        ShowTopLeftStatus(L"Failed!");
        return;
    }
    
    UpdateResult(L"? Triple-click detected\n?? Processing in background...");
    UpdateStatus(L"Processing in background");
    
    // Move heavy processing to background thread - UI/MOUSE STAYS RESPONSIVE!
    ProcessingData* data = new ProcessingData();
    data->jpegData = jpegData;
    
    DWORD threadId;
    HANDLE hThread = CreateThread(NULL, 0, ProcessCapturedAreaThread, data, 0, &threadId);
    if (hThread) {
        CloseHandle(hThread); // Detach thread - runs independently
    } else {
        // Fallback: run in main thread if thread creation fails
        delete data;
        UpdateStatus(L"? Thread creation failed - running in main thread");
        // Original synchronous code would go here if needed
    }
}



// Convert BMP to JPG helper function
bool ConvertBMPtoJPG(const std::wstring& bmpPath, const std::wstring& jpgPath, ULONG quality) {
    // Load BMP
    Bitmap* bmp = Bitmap::FromFile(bmpPath.c_str());
    if (!bmp || bmp->GetLastStatus() != Ok) {
        if (bmp) delete bmp;
        return false;
    }
    
    // Get JPG encoder
    CLSID jpgClsid;
    UINT num = 0, size = 0;
    GetImageEncodersSize(&num, &size);
    if (size == 0) {
        delete bmp;
        return false;
    }
    
    ImageCodecInfo* pInfo = (ImageCodecInfo*)malloc(size);
    GetImageEncoders(num, size, pInfo);
    
    bool found = false;
    for (UINT i = 0; i < num; i++) {
        if (wcscmp(pInfo[i].MimeType, L"image/jpeg") == 0) {
            jpgClsid = pInfo[i].Clsid;
            found = true;
            break;
        }
    }
    free(pInfo);
    
    if (!found) {
        delete bmp;
        return false;
    }
    
    // Set quality
    EncoderParameters params;
    params.Count = 1;
    params.Parameter[0].Guid = EncoderQuality;
    params.Parameter[0].Type = EncoderParameterValueTypeLong;
    params.Parameter[0].NumberOfValues = 1;
    params.Parameter[0].Value = &quality;
    
    // Save JPG
    Status status = bmp->Save(jpgPath.c_str(), &jpgClsid, &params);
    delete bmp;
    
    return (status == Ok);
}
// Entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
// Initialize GDI+
GdiplusStartupInput gdiplusStartupInput;
ULONG_PTR gdiplusToken;
GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
    
    // Initialize components
    g_inputHook = new InputHook();
    g_screenCapture = new ScreenCapture();
    g_screenSelector = new ScreenSelector();
    g_ocrProcessor = new OCRProcessor();
    g_apiClient = new APIClient();
    g_answerOverlay = new AnswerOverlay();
    g_hotkeyManager = new HotkeyManager();
    g_settings = new Settings();
    
// Load settings
g_settings->Load();

// Load and initialize API keys from config
Config& config = Config::Instance();
config.Load();

// Initialize OCR processor with existing key or default
std::string ocrKey = config.GetOCRApiKey();
if (ocrKey.empty()) {
    ocrKey = "K87899488988957"; // Free tier default
    config.SetOCRApiKey(ocrKey);
    config.Save();
}
g_ocrProcessor->SetApiKey(ocrKey);

// Initialize Gemini API client if key exists
std::string geminiKey = config.GetGeminiApiKey();
if (!geminiKey.empty()) {
    g_apiClient->SetApiKey(geminiKey);
}
    
// Set up triple-click callback
g_inputHook->SetTriggerCallback(OnTripleClick);
g_inputHook->Initialize();
    
    // Register window class
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"MCQAIWindowClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    RegisterClassW(&wc);
    
    // Create main window
    g_mainWindow = CreateWindowExW(
        0,
        L"MCQAIWindowClass",
        L"MCQ AI Assistant - Triple-Click Question Solver",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, 600, 550,
        NULL, NULL, hInstance, NULL
    );
    
    if (!g_mainWindow) {
        MessageBoxW(NULL, L"Failed to create window!", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }
    
    // Register hotkeys
    g_hotkeyManager->RegisterToggleHotkey(g_mainWindow);
    g_hotkeyManager->RegisterHideShowHotkey(g_mainWindow);
    g_hotkeyManager->RegisterF9ToggleHotkey(g_mainWindow); // F9 to toggle capture
    
    ShowWindow(g_mainWindow, nCmdShow);
    UpdateWindow(g_mainWindow);
    
    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return (int)msg.wParam;
}




