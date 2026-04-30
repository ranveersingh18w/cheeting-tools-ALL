#include "../include/screen_selector.h"
#include <gdiplus.h>
#include <windowsx.h>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

// Helper function
int GetEncoderClsid(const WCHAR* format, CLSID* pClsid);

static ScreenSelector* g_selector = nullptr;
static bool g_selectionComplete = false;
static RECT g_selectedRect = {0};

ScreenSelector::ScreenSelector() : overlayWindow(nullptr), isSelecting(false) {
    g_selector = this;
    startPoint = {0, 0};
    endPoint = {0, 0};
}

ScreenSelector::~ScreenSelector() {
    if (overlayWindow) {
        DestroyWindow(overlayWindow);
    }
    g_selector = nullptr;
}

void ScreenSelector::CreateOverlayWindow() {
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = OverlayProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"ScreenSelectorOverlay";
    wc.hCursor = LoadCursor(NULL, IDC_CROSS);
    wc.hbrBackground = (HBRUSH)GetStockObject(NULL_BRUSH);
    RegisterClassW(&wc);
    
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    
    // Create fullscreen overlay window
    overlayWindow = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        L"ScreenSelectorOverlay",
        L"Select Area",
        WS_POPUP,
        0, 0, screenWidth, screenHeight,
        NULL, NULL, GetModuleHandle(NULL), this
    );
    
    // Semi-transparent dark overlay
    SetLayeredWindowAttributes(overlayWindow, 0, 180, LWA_ALPHA);
}

void ScreenSelector::ShowOverlay() {
    if (!overlayWindow) {
        CreateOverlayWindow();
    }
    
    // Remove WS_EX_TRANSPARENT to capture mouse
    SetWindowLong(overlayWindow, GWL_EXSTYLE, 
                  GetWindowLong(overlayWindow, GWL_EXSTYLE) & ~WS_EX_TRANSPARENT);
    
    ShowWindow(overlayWindow, SW_SHOW);
    SetForegroundWindow(overlayWindow);
}

void ScreenSelector::HideOverlay() {
    if (overlayWindow) {
        ShowWindow(overlayWindow, SW_HIDE);
    }
}

bool ScreenSelector::SelectArea(RECT& selectedArea) {
g_selectionComplete = false;
g_selectedRect = {0};
    
ShowOverlay();
    
// Message loop until selection complete or cancelled
MSG msg;
while (!g_selectionComplete) {
    if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            break;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    Sleep(1); // Reduced from 10ms to 1ms for smoother selection
}
    
    HideOverlay();
    
    if (g_selectedRect.right > g_selectedRect.left && 
        g_selectedRect.bottom > g_selectedRect.top) {
        selectedArea = g_selectedRect;
        return true;
    }
    
    return false;
}

bool ScreenSelector::CaptureSelectedArea(const RECT& area, std::vector<BYTE>& imageData) {
    int width = area.right - area.left;
    int height = area.bottom - area.top;
    
    char debugMsg[512];
    sprintf_s(debugMsg, "Capturing area: %dx%d at (%d,%d)", width, height, area.left, area.top);
    OutputDebugStringA(debugMsg);
    
    if (width <= 0 || height <= 0) {
        OutputDebugStringA("ERROR: Invalid area dimensions");
        return false;
    }
    
    // Capture screen area
    HDC screenDC = GetDC(NULL);
    HDC memDC = CreateCompatibleDC(screenDC);
    HBITMAP bitmap = CreateCompatibleBitmap(screenDC, width, height);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, bitmap);
    
    BitBlt(memDC, 0, 0, width, height, screenDC, area.left, area.top, SRCCOPY);
    
    // Convert to JPEG in memory
    Bitmap* gdiBitmap = Bitmap::FromHBITMAP(bitmap, NULL);
    
    if (!gdiBitmap || gdiBitmap->GetLastStatus() != Ok) {
        OutputDebugStringA("ERROR: Failed to create GDI+ bitmap");
        SelectObject(memDC, oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(memDC);
        ReleaseDC(NULL, screenDC);
        return false;
    }
    
    IStream* stream = NULL;
    CreateStreamOnHGlobal(NULL, TRUE, &stream);
    
    CLSID jpegClsid;
    int result = GetEncoderClsid(L"image/jpeg", &jpegClsid);
    
    if (result == -1) {
        OutputDebugStringA("ERROR: JPEG encoder not found!");
        stream->Release();
        delete gdiBitmap;
        SelectObject(memDC, oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(memDC);
        ReleaseDC(NULL, screenDC);
        return false;
    }
    
    EncoderParameters encoderParams;
    encoderParams.Count = 1;
    encoderParams.Parameter[0].Guid = EncoderQuality;
    encoderParams.Parameter[0].Type = EncoderParameterValueTypeLong;
    encoderParams.Parameter[0].NumberOfValues = 1;
    ULONG quality = 85;
    encoderParams.Parameter[0].Value = &quality;
    
    Status status = gdiBitmap->Save(stream, &jpegClsid, &encoderParams);
    
    if (status != Ok) {
        sprintf_s(debugMsg, "ERROR: GDI+ Save failed with status %d", status);
        OutputDebugStringA(debugMsg);
        stream->Release();
        delete gdiBitmap;
        SelectObject(memDC, oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(memDC);
        ReleaseDC(NULL, screenDC);
        return false;
    }
    
    // Get data from stream
    HGLOBAL hGlobal;
    GetHGlobalFromStream(stream, &hGlobal);
    SIZE_T size = GlobalSize(hGlobal);
    void* data = GlobalLock(hGlobal);
    
    if (size == 0 || !data) {
        OutputDebugStringA("ERROR: No JPEG data in stream");
        GlobalUnlock(hGlobal);
        stream->Release();
        delete gdiBitmap;
        SelectObject(memDC, oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(memDC);
        ReleaseDC(NULL, screenDC);
        return false;
    }
    
    imageData.assign((BYTE*)data, (BYTE*)data + size);
    
    sprintf_s(debugMsg, "JPEG created: %zu KB", size / 1024);
    OutputDebugStringA(debugMsg);
    
    GlobalUnlock(hGlobal);
    stream->Release();
    delete gdiBitmap;
    SelectObject(memDC, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(memDC);
    ReleaseDC(NULL, screenDC);
    
    return true;
}

int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0;
    UINT size = 0;
    GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    
    ImageCodecInfo* pImageCodecInfo = (ImageCodecInfo*)(malloc(size));
    if (pImageCodecInfo == NULL) return -1;
    
    GetImageEncoders(num, size, pImageCodecInfo);
    
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            free(pImageCodecInfo);
            return j;
        }
    }
    
    free(pImageCodecInfo);
    return -1;
}

LRESULT CALLBACK ScreenSelector::OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_LBUTTONDOWN: {
            if (g_selector) {
                g_selector->isSelecting = true;
                g_selector->startPoint.x = GET_X_LPARAM(lParam);
                g_selector->startPoint.y = GET_Y_LPARAM(lParam);
                SetCapture(hwnd);
            }
            return 0;
        }
        
        case WM_MOUSEMOVE: {
            if (g_selector && g_selector->isSelecting) {
                g_selector->endPoint.x = GET_X_LPARAM(lParam);
                g_selector->endPoint.y = GET_Y_LPARAM(lParam);
                InvalidateRect(hwnd, NULL, TRUE);
            }
            return 0;
        }
        
        case WM_LBUTTONUP: {
            if (g_selector && g_selector->isSelecting) {
                g_selector->isSelecting = false;
                ReleaseCapture();
                
                // Calculate selected rectangle
                POINT p1 = g_selector->startPoint;
                POINT p2 = g_selector->endPoint;
                
                g_selectedRect.left = min(p1.x, p2.x);
                g_selectedRect.top = min(p1.y, p2.y);
                g_selectedRect.right = max(p1.x, p2.x);
                g_selectedRect.bottom = max(p1.y, p2.y);
                
                g_selectionComplete = true;
            }
            return 0;
        }
        
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            
            if (g_selector && g_selector->isSelecting) {
                // Draw selection rectangle
                HPEN pen = CreatePen(PS_SOLID, 2, RGB(0, 255, 0));
                HPEN oldPen = (HPEN)SelectObject(hdc, pen);
                HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
                
                Rectangle(hdc, 
                         g_selector->startPoint.x, 
                         g_selector->startPoint.y,
                         g_selector->endPoint.x, 
                         g_selector->endPoint.y);
                
                SelectObject(hdc, oldPen);
                SelectObject(hdc, oldBrush);
                DeleteObject(pen);
                
                // Draw instructions
                SetTextColor(hdc, RGB(255, 255, 255));
                SetBkMode(hdc, TRANSPARENT);
                RECT textRect = {10, 10, 500, 50};
                DrawTextW(hdc, L"?? Drag to select MCQ area (ESC to cancel)", -1, &textRect, DT_LEFT);
            }
            
            EndPaint(hwnd, &ps);
            return 0;
        }
        
        case WM_KEYDOWN: {
            if (wParam == VK_ESCAPE) {
                // Cancel selection
                g_selectionComplete = true;
                g_selectedRect = {0};
            }
            return 0;
        }
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}
