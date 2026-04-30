#include "../include/snip_overlay.h"
#include <windowsx.h>
#include <stdio.h>

static POINT g_startPoint = {0};
static POINT g_endPoint = {0};
static bool g_isSelecting = false;
static RECT* g_outputRect = nullptr;

LRESULT CALLBACK SnipOverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
            g_outputRect = (RECT*)cs->lpCreateParams;
            g_isSelecting = false;
            return 0;
        }
        
        case WM_LBUTTONDOWN: {
            g_startPoint.x = GET_X_LPARAM(lParam);
            g_startPoint.y = GET_Y_LPARAM(lParam);
            g_endPoint = g_startPoint;
            g_isSelecting = true;
            SetCapture(hwnd);
            return 0;
        }
        
        case WM_MOUSEMOVE: {
            if (g_isSelecting) {
                g_endPoint.x = GET_X_LPARAM(lParam);
                g_endPoint.y = GET_Y_LPARAM(lParam);
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        
        case WM_LBUTTONUP: {
            if (g_isSelecting) {
                ReleaseCapture();
                g_isSelecting = false;
                
                // Store selection
                if (g_outputRect) {
                    g_outputRect->left = min(g_startPoint.x, g_endPoint.x);
                    g_outputRect->top = min(g_startPoint.y, g_endPoint.y);
                    g_outputRect->right = max(g_startPoint.x, g_endPoint.x);
                    g_outputRect->bottom = max(g_startPoint.y, g_endPoint.y);
                }
                
                DestroyWindow(hwnd);
            }
            return 0;
        }
        
        case WM_KEYDOWN: {
            if (wParam == VK_ESCAPE) {
                // Cancel selection
                if (g_outputRect) {
                    g_outputRect->left = 0;
                    g_outputRect->right = 0;
                    g_outputRect->top = 0;
                    g_outputRect->bottom = 0;
                }
                DestroyWindow(hwnd);
            }
            return 0;
        }
        
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            
            // Draw semi-transparent overlay
            RECT clientRect;
            GetClientRect(hwnd, &clientRect);
            
            // Create semi-transparent brush
            HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(hdc, &clientRect, brush);
            DeleteObject(brush);
            
            if (g_isSelecting && (g_startPoint.x != g_endPoint.x || g_startPoint.y != g_endPoint.y)) {
                // Draw selection rectangle
                RECT selRect;
                selRect.left = min(g_startPoint.x, g_endPoint.x);
                selRect.top = min(g_startPoint.y, g_endPoint.y);
                selRect.right = max(g_startPoint.x, g_endPoint.x);
                selRect.bottom = max(g_startPoint.y, g_endPoint.y);
                
                // Clear selected area (show what will be captured)
                brush = CreateSolidBrush(RGB(255, 255, 255));
                FillRect(hdc, &selRect, brush);
                DeleteObject(brush);
                
                // Draw red border
                HPEN pen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
                HPEN oldPen = (HPEN)SelectObject(hdc, pen);
                HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
                
                Rectangle(hdc, selRect.left, selRect.top, selRect.right, selRect.bottom);
                
                SelectObject(hdc, oldBrush);
                SelectObject(hdc, oldPen);
                DeleteObject(pen);
                
                // Draw dimensions text
                wchar_t text[100];
                int width = selRect.right - selRect.left;
                int height = selRect.bottom - selRect.top;
                _snwprintf_s(text, 100, _TRUNCATE, L"%d x %d", width, height);
                
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(255, 255, 0));
                HFONT font = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                       CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                       DEFAULT_PITCH | FF_SWISS, L"Arial");
                HFONT oldFont = (HFONT)SelectObject(hdc, font);
                TextOutW(hdc, selRect.left + 10, selRect.top + 10, text, wcslen(text));
                SelectObject(hdc, oldFont);
                DeleteObject(font);
            }
            
            // Draw instruction text
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));
            HFONT font = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                   CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                                   DEFAULT_PITCH | FF_SWISS, L"Arial");
            HFONT oldFont = (HFONT)SelectObject(hdc, font);
            
            const wchar_t* instruction = L"Drag to select the MCQ question area (Press ESC to cancel)";
            SIZE textSize;
            GetTextExtentPoint32W(hdc, instruction, wcslen(instruction), &textSize);
            
            int x = (clientRect.right - textSize.cx) / 2;
            int y = 50;
            TextOutW(hdc, x, y, instruction, wcslen(instruction));
            
            SelectObject(hdc, oldFont);
            DeleteObject(font);
            
            EndPaint(hwnd, &ps);
            return 0;
        }
        
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

bool ShowSnippingOverlay(RECT* outRect) {
    // Register window class
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = SnipOverlayProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"MCQSnipOverlay";
    wc.hCursor = LoadCursor(NULL, IDC_CROSS);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    
    if (!RegisterClassW(&wc)) {
        DWORD error = GetLastError();
        if (error != ERROR_CLASS_ALREADY_EXISTS) {
            return false;
        }
    }
    
    // Get screen dimensions
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    
    // Create fullscreen overlay window
    HWND overlay = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        L"MCQSnipOverlay",
        L"Select Region",
        WS_POPUP,
        0, 0, screenWidth, screenHeight,
        NULL, NULL, GetModuleHandle(NULL), outRect
    );
    
    if (!overlay) {
        return false;
    }
    
    // Make window semi-transparent (50% opacity)
    SetLayeredWindowAttributes(overlay, 0, 128, LWA_ALPHA);
    
    ShowWindow(overlay, SW_SHOW);
    UpdateWindow(overlay);
    SetForegroundWindow(overlay);
    
    // Message loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    UnregisterClassW(L"MCQSnipOverlay", GetModuleHandle(NULL));
    
    // Check if valid region was selected
    return (outRect->right > outRect->left && outRect->bottom > outRect->top);
}
