#include <windows.h>
#include <string>
#include <thread>
#include <gdiplus.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_GDI_IMPLEMENTATION

#include "../include/nuklear.h"
#include "../include/nuklear_gdi.h"

#include "../include/input_hook.h"
#include "../include/screen_capture.h"
#include "../include/screen_selector.h"
#include "../include/ocr_processor.h"
#include "../include/api_client.h"
#include "../include/config.h"
#include "../include/answer_overlay.h"
#include "../include/hotkey_manager.h"
#include "../include/settings.h"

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
bool g_isEnabled = false;
bool g_isUIVisible = true;

// Nuklear context
struct nk_context* g_nkContext = nullptr;
GdiFont* g_nkFont = nullptr;

// UI State
char g_geminiKey[256] = "";
char g_ocrKey[256] = "";
char g_statusMessage[512] = "Ready";
char g_resultText[2048] = "";
char g_ocrOutput[2048] = "";

const char* g_colorNames[] = {"Red", "Blue", "Green", "Black", "White", "Yellow"};
const char* g_verticalPos[] = {"Top", "Middle", "Bottom"};
const char* g_horizontalPos[] = {"Left", "Center", "Right"};

// Hotkey IDs
#define HOTKEY_TOGGLE 9001
#define HOTKEY_HIDE 9002

// Forward declarations
void OnTripleClick();
void ProcessScreenshot();
void ToggleCapture();
void ToggleUIVisibility();
void SaveConfiguration();
void UpdateStatus(const std::string& status);
void UpdateResult(const std::string& result);
void UpdateOCROutput(const std::string& text);
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Helper function to get color from preset
struct nk_color GetPresetColor(int preset) {
    switch (preset) {
        case 0: return nk_rgb(255, 0, 0);      // Red
        case 1: return nk_rgb(0, 100, 255);    // Blue
        case 2: return nk_rgb(0, 255, 0);      // Green
        case 3: return nk_rgb(0, 0, 0);        // Black
        case 4: return nk_rgb(255, 255, 255);  // White
        case 5: return nk_rgb(255, 255, 0);    // Yellow
        default: return nk_rgb(0, 255, 0);     // Green default
    }
}

// Get actual RGB values for answer overlay
void GetColorRGB(int preset, int& r, int& g, int& b) {
    switch (preset) {
        case 0: r=255; g=0; b=0; break;      // Red
        case 1: r=0; g=100; b=255; break;    // Blue
        case 2: r=0; g=255; b=0; break;      // Green
        case 3: r=0; g=0; b=0; break;        // Black
        case 4: r=255; g=255; b=255; break;  // White
        case 5: r=255; g=255; b=0; break;    // Yellow
        default: r=0; g=255; b=0; break;     // Green default
    }
}

// Processing data structure
struct ProcessingData {
    std::vector<BYTE> jpegData;
};

// Background thread for processing screenshot
DWORD WINAPI ProcessCapturedAreaThread(LPVOID param) {
    ProcessingData* data = (ProcessingData*)param;
    
    UpdateStatus("Extracting text from image...");
    
    std::string extractedText;
    if (g_ocrProcessor && g_ocrProcessor->ExtractTextFromMemory(data->jpegData, extractedText)) {
        UpdateOCROutput(extractedText);
        UpdateStatus("Analyzing with AI...");
        
        std::string answer;
        if (g_apiClient && g_apiClient->AnalyzeQuestion(extractedText, answer)) {
            UpdateResult(answer);
            UpdateStatus("Answer ready!");
            
            // Show answer overlay
            if (g_answerOverlay && g_settings) {
                // Get color from preset
                int r, g, b;
                GetColorRGB(g_settings->answerColorPreset, r, g, b);
                
                // Calculate position based on preset
                int screenWidth = GetSystemMetrics(SM_CXSCREEN);
                int screenHeight = GetSystemMetrics(SM_CYSCREEN);
                int boxWidth = 400;
                int boxHeight = 150;
                
                int x, y;
                // Horizontal
                if (g_settings->answerPosHorizontal == 0) x = 50; // Left
                else if (g_settings->answerPosHorizontal == 1) x = (screenWidth - boxWidth) / 2; // Center
                else x = screenWidth - boxWidth - 50; // Right
                
                // Vertical
                if (g_settings->answerPosVertical == 0) y = 50; // Top
                else if (g_settings->answerPosVertical == 1) y = (screenHeight - boxHeight) / 2; // Middle
                else y = screenHeight - boxHeight - 50; // Bottom
                
                g_answerOverlay->SetPosition(x, y);
                g_answerOverlay->SetSize(boxWidth, boxHeight);
                g_answerOverlay->SetFontSize(g_settings->answerFontSize);
                g_answerOverlay->SetBackgroundColor(r, g, b);
                g_answerOverlay->SetTransparency(g_settings->answerTransparency);
                g_answerOverlay->ShowAnswer(answer, g_settings->answerDisplayDuration);
            }
        } else {
            UpdateStatus("AI analysis failed");
            UpdateResult("Error: Could not get answer from AI");
        }
    } else {
        UpdateStatus("OCR failed");
        UpdateResult("Error: Could not extract text from image");
    }
    
    delete data;
    return 0;
}

void ProcessScreenshot() {
    if (!g_screenSelector) return;
    
    UpdateStatus("Capturing full screen...");
    
    // Get full screen dimensions
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    RECT fullScreen = {0, 0, screenWidth, screenHeight};
    
    // Capture full screen to memory
    std::vector<BYTE> jpegData;
    if (g_screenSelector->CaptureSelectedArea(fullScreen, jpegData)) {
        UpdateStatus("Processing in background...");
        
        // Move to background thread
        ProcessingData* data = new ProcessingData();
        data->jpegData = jpegData;
        
        DWORD threadId;
        HANDLE hThread = CreateThread(NULL, 0, ProcessCapturedAreaThread, data, 0, &threadId);
        if (hThread) {
            CloseHandle(hThread);
        } else {
            delete data;
            UpdateStatus("Thread creation failed!");
        }
    } else {
        UpdateStatus("Capture failed!");
    }
}

void OnTripleClick() {
    if (g_isEnabled) {
        ProcessScreenshot();
    }
}

void ToggleCapture() {
    g_isEnabled = !g_isEnabled;
    if (g_isEnabled) {
        UpdateStatus("Capture ENABLED - Triple-click anywhere");
    } else {
        UpdateStatus("Capture DISABLED");
    }
}

void ToggleUIVisibility() {
    g_isUIVisible = !g_isUIVisible;
    ShowWindow(g_mainWindow, g_isUIVisible ? SW_SHOW : SW_HIDE);
}

void SaveConfiguration() {
    if (!g_settings) return;
    
    // Save API keys
    g_settings->geminiApiKey = g_geminiKey;
    
    // Auto-fill OCR key if empty
    if (strlen(g_ocrKey) == 0) {
        Config& config = Config::Instance();
        std::string ocrKey = config.GetOCRApiKey();
        if (ocrKey.empty()) {
            ocrKey = "K82392558688957";
        }
        strcpy_s(g_ocrKey, sizeof(g_ocrKey), ocrKey.c_str());
    }
    g_settings->ocrApiKey = g_ocrKey;
    
    // Update API clients
    if (g_apiClient) g_apiClient->SetApiKey(g_settings->geminiApiKey);
    if (g_ocrProcessor) g_ocrProcessor->SetApiKey(g_settings->ocrApiKey);
    
    // Save to config
    Config& config = Config::Instance();
    config.SetGeminiApiKey(g_settings->geminiApiKey);
    config.SetOCRApiKey(g_settings->ocrApiKey);
    config.Save();
    
    // Save settings
    g_settings->Save();
    
    UpdateStatus("Configuration saved!");
}

void UpdateStatus(const std::string& status) {
    strcpy_s(g_statusMessage, sizeof(g_statusMessage), status.c_str());
}

void UpdateResult(const std::string& result) {
    strcpy_s(g_resultText, sizeof(g_resultText), result.c_str());
}

void UpdateOCROutput(const std::string& text) {
    strcpy_s(g_ocrOutput, sizeof(g_ocrOutput), text.c_str());
}

// Window procedure
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
            
        case WM_HOTKEY:
            if (wParam == HOTKEY_TOGGLE) {
                ToggleCapture();
            } else if (wParam == HOTKEY_HIDE) {
                ToggleUIVisibility();
            }
            return 0;
    }
    
    if (nk_gdi_handle_event(hwnd, msg, wParam, lParam))
        return 0;
    
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// Main entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Initialize GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
    
    // Register window class
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"MCQAINuklearClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);
    
    // Create window
    RECT rect = {0, 0, 800, 600};
    AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, 0);
    g_mainWindow = CreateWindowExW(
        0, L"MCQAINuklearClass", L"MCQ AI Assistant - Pro",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, hInstance, NULL
    );
    
    // Initialize Nuklear
    g_nkFont = nk_gdifont_create("Consolas", 14);
    g_nkContext = nk_gdi_init(g_nkFont, GetDC(g_mainWindow), 800, 600);
    
    // Set hacking theme colors
    struct nk_color table[NK_COLOR_COUNT];
    table[NK_COLOR_TEXT] = nk_rgb(0, 255, 0);                    // Green text
    table[NK_COLOR_WINDOW] = nk_rgb(10, 10, 10);                 // Dark background
    table[NK_COLOR_HEADER] = nk_rgb(20, 20, 20);                 // Dark header
    table[NK_COLOR_BORDER] = nk_rgb(0, 255, 0);                  // Green borders
    table[NK_COLOR_BUTTON] = nk_rgb(30, 30, 30);                 // Dark buttons
    table[NK_COLOR_BUTTON_HOVER] = nk_rgb(0, 150, 0);            // Green hover
    table[NK_COLOR_BUTTON_ACTIVE] = nk_rgb(0, 200, 0);           // Bright green active
    table[NK_COLOR_TOGGLE] = nk_rgb(20, 20, 20);
    table[NK_COLOR_TOGGLE_HOVER] = nk_rgb(30, 30, 30);
    table[NK_COLOR_TOGGLE_CURSOR] = nk_rgb(0, 255, 0);
    table[NK_COLOR_SELECT] = nk_rgb(20, 20, 20);
    table[NK_COLOR_SELECT_ACTIVE] = nk_rgb(0, 255, 0);
    table[NK_COLOR_SLIDER] = nk_rgb(20, 20, 20);
    table[NK_COLOR_SLIDER_CURSOR] = nk_rgb(0, 255, 0);
    table[NK_COLOR_SLIDER_CURSOR_HOVER] = nk_rgb(0, 200, 0);
    table[NK_COLOR_SLIDER_CURSOR_ACTIVE] = nk_rgb(0, 255, 0);
    table[NK_COLOR_PROPERTY] = nk_rgb(20, 20, 20);
    table[NK_COLOR_EDIT] = nk_rgb(15, 15, 15);
    table[NK_COLOR_EDIT_CURSOR] = nk_rgb(0, 255, 0);
    table[NK_COLOR_COMBO] = nk_rgb(20, 20, 20);
    table[NK_COLOR_CHART] = nk_rgb(20, 20, 20);
    table[NK_COLOR_CHART_COLOR] = nk_rgb(0, 255, 0);
    table[NK_COLOR_CHART_COLOR_HIGHLIGHT] = nk_rgb(0, 200, 0);
    table[NK_COLOR_SCROLLBAR] = nk_rgb(20, 20, 20);
    table[NK_COLOR_SCROLLBAR_CURSOR] = nk_rgb(0, 150, 0);
    table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nk_rgb(0, 200, 0);
    table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgb(0, 255, 0);
    table[NK_COLOR_TAB_HEADER] = nk_rgb(20, 20, 20);
    nk_style_from_table(g_nkContext, table);
    
    // Initialize components
    g_settings = new Settings();
    g_settings->Load();
    
    // Load saved keys
    strcpy_s(g_geminiKey, sizeof(g_geminiKey), g_settings->geminiApiKey.c_str());
    strcpy_s(g_ocrKey, sizeof(g_ocrKey), g_settings->ocrApiKey.c_str());
    
    // Load and initialize API keys from config
    Config& config = Config::Instance();
    config.Load();
    
    // Initialize OCR processor with existing key or default
    std::string ocrKey = config.GetOCRApiKey();
    if (ocrKey.empty()) {
        ocrKey = "K82392558688957";
        config.SetOCRApiKey(ocrKey);
        config.Save();
    }
    
    // Update UI fields if empty
    if (strlen(g_ocrKey) == 0) {
        strcpy_s(g_ocrKey, sizeof(g_ocrKey), ocrKey.c_str());
        g_settings->ocrApiKey = ocrKey;
    }
    
    g_inputHook = new InputHook();
    g_screenCapture = new ScreenCapture();
    g_screenSelector = new ScreenSelector();
    g_ocrProcessor = new OCRProcessor();
    g_apiClient = new APIClient();
    g_answerOverlay = new AnswerOverlay();
    g_hotkeyManager = new HotkeyManager();
    
    // Set API keys
    g_ocrProcessor->SetApiKey(g_settings->ocrApiKey);
    if (!g_settings->geminiApiKey.empty()) {
        g_apiClient->SetApiKey(g_settings->geminiApiKey);
    }
    
    // Set up hooks and hotkeys
    g_inputHook->SetTriggerCallback(OnTripleClick);
    g_inputHook->Initialize();
    
    RegisterHotKey(g_mainWindow, HOTKEY_TOGGLE, MOD_CONTROL | MOD_SHIFT, 'D');
    RegisterHotKey(g_mainWindow, HOTKEY_HIDE, MOD_CONTROL | MOD_SHIFT, 'H');
    
    ShowWindow(g_mainWindow, nCmdShow);
    UpdateWindow(g_mainWindow);
    
    UpdateStatus("Ready - Press Ctrl+Shift+D to toggle capture");
    
    // Main loop
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
        
        // Nuklear UI
        nk_input_begin(g_nkContext);
        nk_input_end(g_nkContext);
        
        // Main window
        if (nk_begin(g_nkContext, "MCQ AI Assistant - Pro Edition", nk_rect(0, 0, 800, 600),
            NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
            
            // Status section
            nk_layout_row_dynamic(g_nkContext, 30, 1);
            nk_label(g_nkContext, "=== SYSTEM STATUS ===", NK_TEXT_CENTERED);
            nk_layout_row_dynamic(g_nkContext, 25, 1);
            nk_label(g_nkContext, g_statusMessage, NK_TEXT_LEFT);
            
            // Control buttons
            nk_layout_row_dynamic(g_nkContext, 40, 2);
            if (nk_button_label(g_nkContext, g_isEnabled ? "[DISABLE CAPTURE]" : "[ENABLE CAPTURE]")) {
                ToggleCapture();
            }
            if (nk_button_label(g_nkContext, "[SAVE CONFIG]")) {
                SaveConfiguration();
            }
            
            // Configuration section
            nk_layout_row_dynamic(g_nkContext, 30, 1);
            nk_label(g_nkContext, "=== API CONFIGURATION ===", NK_TEXT_CENTERED);
            
            nk_layout_row_dynamic(g_nkContext, 25, 1);
            nk_label(g_nkContext, "Gemini API Key:", NK_TEXT_LEFT);
            nk_layout_row_dynamic(g_nkContext, 30, 1);
            nk_edit_string_zero_terminated(g_nkContext, NK_EDIT_FIELD, g_geminiKey, sizeof(g_geminiKey), nk_filter_default);
            
            // Answer customization
            nk_layout_row_dynamic(g_nkContext, 30, 1);
            nk_label(g_nkContext, "=== ANSWER DISPLAY SETTINGS ===", NK_TEXT_CENTERED);
            
            nk_layout_row_dynamic(g_nkContext, 25, 2);
            nk_label(g_nkContext, "Color:", NK_TEXT_LEFT);
            g_settings->answerColorPreset = nk_combo(g_nkContext, g_colorNames, 6, g_settings->answerColorPreset, 25, nk_vec2(200, 200));
            
            nk_label(g_nkContext, "Transparency:", NK_TEXT_LEFT);
            nk_layout_row_dynamic(g_nkContext, 25, 1);
            g_settings->answerTransparency = nk_slide_int(g_nkContext, 0, g_settings->answerTransparency, 100, 1);
            
            nk_layout_row_dynamic(g_nkContext, 25, 2);
            nk_label(g_nkContext, "Vertical Position:", NK_TEXT_LEFT);
            g_settings->answerPosVertical = nk_combo(g_nkContext, g_verticalPos, 3, g_settings->answerPosVertical, 25, nk_vec2(200, 200));
            
            nk_label(g_nkContext, "Horizontal Position:", NK_TEXT_LEFT);
            g_settings->answerPosHorizontal = nk_combo(g_nkContext, g_horizontalPos, 3, g_settings->answerPosHorizontal, 25, nk_vec2(200, 200));
            
            nk_label(g_nkContext, "Font Size:", NK_TEXT_LEFT);
            nk_layout_row_dynamic(g_nkContext, 25, 1);
            g_settings->answerFontSize = nk_slide_int(g_nkContext, 20, g_settings->answerFontSize, 200, 5);
            
            // Results section
            nk_layout_row_dynamic(g_nkContext, 30, 1);
            nk_label(g_nkContext, "=== OCR OUTPUT ===", NK_TEXT_CENTERED);
            nk_layout_row_dynamic(g_nkContext, 80, 1);
            nk_edit_string_zero_terminated(g_nkContext, NK_EDIT_BOX | NK_EDIT_READ_ONLY, g_ocrOutput, sizeof(g_ocrOutput), nk_filter_default);
            
            nk_layout_row_dynamic(g_nkContext, 30, 1);
            nk_label(g_nkContext, "=== AI ANSWER ===", NK_TEXT_CENTERED);
            nk_layout_row_dynamic(g_nkContext, 80, 1);
            nk_edit_string_zero_terminated(g_nkContext, NK_EDIT_BOX | NK_EDIT_READ_ONLY, g_resultText, sizeof(g_resultText), nk_filter_default);
        }
        nk_end(g_nkContext);
        
        // Render
        nk_gdi_render(nk_rgb(10, 10, 10));
    }
    
    // Cleanup
    UnregisterHotKey(g_mainWindow, HOTKEY_TOGGLE);
    UnregisterHotKey(g_mainWindow, HOTKEY_HIDE);
    
    delete g_inputHook;
    delete g_screenCapture;
    delete g_screenSelector;
    delete g_ocrProcessor;
    delete g_apiClient;
    delete g_answerOverlay;
    delete g_hotkeyManager;
    delete g_settings;
    
    nk_gdifont_del(g_nkFont);
    nk_gdi_shutdown();
    GdiplusShutdown(gdiplusToken);
    
    return 0;
}
