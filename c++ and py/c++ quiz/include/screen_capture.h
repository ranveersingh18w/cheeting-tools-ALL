#pragma once
#ifndef SCREEN_CAPTURE_H
#define SCREEN_CAPTURE_H

#include <windows.h>
#include <string>
#include <vector>

class ScreenCapture {
public:
    ScreenCapture();
    ~ScreenCapture();

    // Capture full screen
    bool CaptureFullScreen(std::vector<BYTE>& imageData);
    
    // Capture area around cursor
    bool CaptureCursorArea(std::vector<BYTE>& imageData, int width = 800, int height = 600);
    
    // Capture specific region (like Windows Snip)
    bool CaptureRegion(const RECT& region, std::vector<BYTE>& imageData);
    
    // NEW: Capture and convert directly to JPEG
    bool CaptureCursorAreaAsJPEG(std::vector<BYTE>& jpegData, int width = 800, int height = 600, ULONG quality = 75);
    
    // Save captured image to file (for debugging)
    bool SaveToFile(const std::vector<BYTE>& imageData, const std::wstring& filename);
    
    // Convert to base64 for API transmission
    std::string ToBase64(const std::vector<BYTE>& imageData);

private:
    HDC screenDC;
    HDC memDC;
    HBITMAP bitmap;
    
    // Get bitmap data
    bool GetBitmapData(HBITMAP hBitmap, std::vector<BYTE>& imageData);
};

#endif // SCREEN_CAPTURE_H
