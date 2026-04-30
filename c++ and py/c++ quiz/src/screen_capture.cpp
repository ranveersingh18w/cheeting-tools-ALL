#include "../include/screen_capture.h"
#include "../include/base64.h"
#include <gdiplus.h>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

ScreenCapture::ScreenCapture() : screenDC(nullptr), memDC(nullptr), bitmap(nullptr) {}

ScreenCapture::~ScreenCapture() {
    if (bitmap) DeleteObject(bitmap);
    if (memDC) DeleteDC(memDC);
    if (screenDC) ReleaseDC(NULL, screenDC);
}

bool ScreenCapture::CaptureFullScreen(std::vector<BYTE>& imageData) {
    screenDC = GetDC(NULL);
    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    
    char debugMsg[1024];
    sprintf_s(debugMsg, "Capturing full screen: %dx%d", width, height);
    OutputDebugStringA(debugMsg);
    
    memDC = CreateCompatibleDC(screenDC);
    bitmap = CreateCompatibleBitmap(screenDC, width, height);
    SelectObject(memDC, bitmap);
    
    // Copy entire screen to bitmap
    BitBlt(memDC, 0, 0, width, height, screenDC, 0, 0, SRCCOPY);
    
    return GetBitmapData(bitmap, imageData);
}

bool ScreenCapture::CaptureCursorArea(std::vector<BYTE>& imageData, int width, int height) {
    POINT cursorPos;
    GetCursorPos(&cursorPos);
    
    screenDC = GetDC(NULL);
    
    // Center capture around cursor
    int x = cursorPos.x - width / 2;
    int y = cursorPos.y - height / 2;
    
    // Clamp to screen bounds
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + width > screenWidth) x = screenWidth - width;
    if (y + height > screenHeight) y = screenHeight - height;
    
    memDC = CreateCompatibleDC(screenDC);
    bitmap = CreateCompatibleBitmap(screenDC, width, height);
    SelectObject(memDC, bitmap);
    
    // Copy screen area to bitmap
    BitBlt(memDC, 0, 0, width, height, screenDC, x, y, SRCCOPY);
    
    return GetBitmapData(bitmap, imageData);
}

bool ScreenCapture::CaptureRegion(const RECT& region, std::vector<BYTE>& imageData) {
    screenDC = GetDC(NULL);
    
    int width = region.right - region.left;
    int height = region.bottom - region.top;
    
    memDC = CreateCompatibleDC(screenDC);
    bitmap = CreateCompatibleBitmap(screenDC, width, height);
    SelectObject(memDC, bitmap);
    
    // Copy selected region to bitmap
    BitBlt(memDC, 0, 0, width, height, screenDC, region.left, region.top, SRCCOPY);
    
    return GetBitmapData(bitmap, imageData);
}

bool ScreenCapture::GetBitmapData(HBITMAP hBitmap, std::vector<BYTE>& imageData) {
    BITMAP bmp;
    GetObject(hBitmap, sizeof(BITMAP), &bmp);
    
    BITMAPINFOHEADER bi = {0};
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = bmp.bmWidth;
    bi.biHeight = -bmp.bmHeight; // Top-down
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    bi.biCompression = BI_RGB;
    
    int dataSize = bmp.bmWidth * bmp.bmHeight * 3;
    imageData.resize(dataSize);
    
    HDC hdc = GetDC(NULL);
    GetDIBits(hdc, hBitmap, 0, bmp.bmHeight, imageData.data(), 
              (BITMAPINFO*)&bi, DIB_RGB_COLORS);
    ReleaseDC(NULL, hdc);
    
    return true;
}

std::string ScreenCapture::ToBase64(const std::vector<BYTE>& imageData) {
    // Use the Base64 helper class
    return Base64::Encode(imageData);
}

bool ScreenCapture::SaveToFile(const std::vector<BYTE>& imageData, const std::wstring& filename) {
    // Get bitmap dimensions from the raw data
    // Assuming imageData is in BGR format, 24-bit
    int width = 1000;  // Default width from CaptureCursorArea
    int height = 800;  // Default height
    
    // Create bitmap file header
    BITMAPFILEHEADER fileHeader = {0};
    fileHeader.bfType = 0x4D42; // 'BM'
    fileHeader.bfSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + imageData.size();
    fileHeader.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    
    // Create bitmap info header
    BITMAPINFOHEADER infoHeader = {0};
    infoHeader.biSize = sizeof(BITMAPINFOHEADER);
    infoHeader.biWidth = width;
    infoHeader.biHeight = -height; // Negative for top-down
    infoHeader.biPlanes = 1;
    infoHeader.biBitCount = 24;
    infoHeader.biCompression = BI_RGB;
    infoHeader.biSizeImage = imageData.size();
    
    // Save to file
    HANDLE hFile = CreateFileW(filename.c_str(), GENERIC_WRITE, 0, NULL, 
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }
    
    DWORD written;
    WriteFile(hFile, &fileHeader, sizeof(BITMAPFILEHEADER), &written, NULL);
    WriteFile(hFile, &infoHeader, sizeof(BITMAPINFOHEADER), &written, NULL);
    WriteFile(hFile, imageData.data(), imageData.size(), &written, NULL);
    
    CloseHandle(hFile);
    return true;
}

// NEW: Capture screenshot and convert directly to JPEG in memory
bool ScreenCapture::CaptureCursorAreaAsJPEG(std::vector<BYTE>& jpegData, int width, int height, ULONG quality) {
    // Get cursor position
    POINT cursor;
    GetCursorPos(&cursor);
    
    screenDC = GetDC(NULL);
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    
    // Center around cursor
    int x = cursor.x - width / 2;
    int y = cursor.y - height / 2;
    
    // Adjust if out of bounds
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + width > screenWidth) x = screenWidth - width;
    if (y + height > screenHeight) y = screenHeight - height;
    
    // Create compatible DC and bitmap
    memDC = CreateCompatibleDC(screenDC);
    bitmap = CreateCompatibleBitmap(screenDC, width, height);
    SelectObject(memDC, bitmap);
    
    // Copy screen area to bitmap
    BitBlt(memDC, 0, 0, width, height, screenDC, x, y, SRCCOPY);
    
    // Convert HBITMAP to GDI+ Bitmap
    Bitmap* gdipBitmap = Bitmap::FromHBITMAP(bitmap, NULL);
    if (!gdipBitmap || gdipBitmap->GetLastStatus() != Ok) {
        if (gdipBitmap) delete gdipBitmap;
        return false;
    }
    
    // Get JPEG encoder CLSID
    CLSID jpegClsid;
    UINT num = 0;
    UINT size = 0;
    GetImageEncodersSize(&num, &size);
    if (size == 0) {
        delete gdipBitmap;
        return false;
    }
    
    ImageCodecInfo* pImageCodecInfo = (ImageCodecInfo*)(malloc(size));
    if (!pImageCodecInfo) {
        delete gdipBitmap;
        return false;
    }
    
    GetImageEncoders(num, size, pImageCodecInfo);
    bool found = false;
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, L"image/jpeg") == 0) {
            jpegClsid = pImageCodecInfo[j].Clsid;
            found = true;
            break;
        }
    }
    free(pImageCodecInfo);
    
    if (!found) {
        delete gdipBitmap;
        return false;
    }
    
    // Set JPEG quality
    EncoderParameters encoderParams;
    encoderParams.Count = 1;
    encoderParams.Parameter[0].Guid = EncoderQuality;
    encoderParams.Parameter[0].Type = EncoderParameterValueTypeLong;
    encoderParams.Parameter[0].NumberOfValues = 1;
    encoderParams.Parameter[0].Value = &quality;
    
    // Save to memory stream
    IStream* stream = NULL;
    CreateStreamOnHGlobal(NULL, TRUE, &stream);
    
    Status status = gdipBitmap->Save(stream, &jpegClsid, &encoderParams);
    delete gdipBitmap;
    
    if (status != Ok) {
        stream->Release();
        return false;
    }
    
    // Get JPEG data from stream
    HGLOBAL hGlobal;
    GetHGlobalFromStream(stream, &hGlobal);
    SIZE_T jpegSize = GlobalSize(hGlobal);
    void* pData = GlobalLock(hGlobal);
    
    // Copy to output vector
    jpegData.assign((BYTE*)pData, (BYTE*)pData + jpegSize);
    
    GlobalUnlock(hGlobal);
    stream->Release();
    
    char debugMsg[1024];
    sprintf_s(debugMsg, "JPEG: %dx%d ? %zu KB (quality %lu)", width, height, jpegSize / 1024, quality);
    OutputDebugStringA(debugMsg);
    
    return true;
}

