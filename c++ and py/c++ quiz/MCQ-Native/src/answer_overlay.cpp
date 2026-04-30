#include "../include/answer_overlay.h"
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

static AnswerOverlay* g_overlayInstance = nullptr;

AnswerOverlay::AnswerOverlay() : overlayWindow(nullptr), displayDuration(3000), hideTimer(nullptr),
fontSize(80), posX(20), posY(20), width(150), height(150),
colorR(0), colorG(200), colorB(0), transparency(80), fontName("Consolas"),
isDragging(false) {
    g_overlayInstance = this;
    dragStartPoint = {0, 0};
    CreateOverlayWindow();
}

AnswerOverlay::~AnswerOverlay() {
    Hide();
    if (overlayWindow) {
        DestroyWindow(overlayWindow);
    }
    g_overlayInstance = nullptr;
}

void AnswerOverlay::CreateOverlayWindow() {
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = OverlayProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"MCQAnswerOverlay";
    wc.hbrBackground = CreateSolidBrush(RGB(colorR, colorG, colorB));
    wc.hCursor = LoadCursor(NULL, IDC_SIZEALL); // Move cursor
    RegisterClassW(&wc);
    
    // Create overlay window at configured position
    overlayWindow = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        L"MCQAnswerOverlay",
        L"Answer",
        WS_POPUP,
        posX, posY, width, height,
        NULL, NULL, GetModuleHandle(NULL), this
    );
    
    // Set transparency based on current setting
    int alphaValue = (transparency * 255) / 100;
    SetLayeredWindowAttributes(overlayWindow, 0, alphaValue, LWA_ALPHA);
}

// Customization methods
void AnswerOverlay::SetFontSize(int size) {
    fontSize = size;
    if (overlayWindow) InvalidateRect(overlayWindow, NULL, TRUE);
}

void AnswerOverlay::SetPosition(int x, int y) {
    posX = x;
    posY = y;
    if (overlayWindow) {
        SetWindowPos(overlayWindow, HWND_TOPMOST, posX, posY, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

void AnswerOverlay::SetSize(int w, int h) {
    width = w;
    height = h;
    if (overlayWindow) {
        SetWindowPos(overlayWindow, HWND_TOPMOST, 0, 0, width, height, SWP_NOMOVE | SWP_NOACTIVATE);
    }
}

void AnswerOverlay::SetBackgroundColor(int r, int g, int b) {
    colorR = r;
    colorG = g;
    colorB = b;
    if (overlayWindow) InvalidateRect(overlayWindow, NULL, TRUE);
}

void AnswerOverlay::SetTransparency(int alpha) {
    transparency = alpha;
    if (overlayWindow) {
        // Convert 0-100% to 0-255 alpha
        int alphaValue = (transparency * 255) / 100;
        SetLayeredWindowAttributes(overlayWindow, 0, alphaValue, LWA_ALPHA);
    }
}

void AnswerOverlay::SetFontName(const std::string& name) {
    fontName = name;
    if (overlayWindow) InvalidateRect(overlayWindow, NULL, TRUE);
}

void AnswerOverlay::GetPosition(int& x, int& y) {
    x = posX;
    y = posY;
}

void AnswerOverlay::GetSize(int& w, int& h) {
    w = width;
    h = height;
}

void AnswerOverlay::ShowAnswer(const std::string& answer, int durationMs) {
    if (!overlayWindow) return;
    
    displayDuration = durationMs;
    UpdateAnswer(answer);
    
    // Show window
    ShowWindow(overlayWindow, SW_SHOWNOACTIVATE);
    UpdateWindow(overlayWindow);
    
    // Start hide timer
    if (hideTimer) {
        CloseHandle(hideTimer);
    }
    hideTimer = CreateThread(NULL, 0, HideTimerThread, this, 0, NULL);
}

void AnswerOverlay::Hide() {
    if (overlayWindow) {
        ShowWindow(overlayWindow, SW_HIDE);
    }
}

void AnswerOverlay::SetDisplayDuration(int durationMs) {
    displayDuration = durationMs;
}

void AnswerOverlay::UpdateAnswer(const std::string& answer) {
    // Store answer in window data
    SetWindowTextA(overlayWindow, answer.c_str());
    InvalidateRect(overlayWindow, NULL, TRUE);
}

DWORD WINAPI AnswerOverlay::HideTimerThread(LPVOID param) {
    AnswerOverlay* overlay = (AnswerOverlay*)param;
    Sleep(overlay->displayDuration);
    overlay->Hide();
    return 0;
}

LRESULT CALLBACK AnswerOverlay::OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AnswerOverlay* overlay = (AnswerOverlay*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
            SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return 0;
        }
        
        case WM_PAINT: {
            if (!overlay) break;
            
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            
            RECT rect;
            GetClientRect(hwnd, &rect);
            
            // Fill background with custom color
            HBRUSH colorBrush = CreateSolidBrush(RGB(overlay->colorR, overlay->colorG, overlay->colorB));
            FillRect(hdc, &rect, colorBrush);
            DeleteObject(colorBrush);
            
            // Get answer text
            char answer[256];
            GetWindowTextA(hwnd, answer, 256);
            
            // Draw "Answer:" label
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            
            HFONT labelFont = CreateFontA(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                         CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                         DEFAULT_PITCH | FF_SWISS, overlay->fontName.c_str());
            HFONT oldFont = (HFONT)SelectObject(hdc, labelFont);
            
            RECT labelRect = rect;
            labelRect.top = 20;
            DrawTextA(hdc, "Answer", -1, &labelRect, DT_CENTER | DT_TOP);
            
            // Draw answer letter with custom font and size
            HFONT answerFont = CreateFontA(overlay->fontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                          CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                          DEFAULT_PITCH | FF_SWISS, overlay->fontName.c_str());
            SelectObject(hdc, answerFont);
            
            RECT answerRect = rect;
            answerRect.top = 50;
            
            DrawTextA(hdc, answer, -1, &answerRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            
            SelectObject(hdc, oldFont);
            DeleteObject(labelFont);
            DeleteObject(answerFont);
            
            EndPaint(hwnd, &ps);
            return 0;
        }
        
        case WM_LBUTTONDOWN: {
            if (!overlay) break;
            
            // Start dragging
            overlay->isDragging = true;
            overlay->dragStartPoint.x = LOWORD(lParam);
            overlay->dragStartPoint.y = HIWORD(lParam);
            SetCapture(hwnd);
            return 0;
        }
        
        case WM_MOUSEMOVE: {
            if (!overlay || !overlay->isDragging) break;
            
            // Move window
            POINT cursorPos;
            GetCursorPos(&cursorPos);
            
            int newX = cursorPos.x - overlay->dragStartPoint.x;
            int newY = cursorPos.y - overlay->dragStartPoint.y;
            
            overlay->SetPosition(newX, newY);
            return 0;
        }
        
        case WM_LBUTTONUP: {
            if (!overlay) break;
            
            // Stop dragging
            overlay->isDragging = false;
            ReleaseCapture();
            return 0;
        }
        
        case WM_RBUTTONDOWN: {
            // Right-click to dismiss
            if (g_overlayInstance) {
                g_overlayInstance->Hide();
            }
            return 0;
        }
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}
