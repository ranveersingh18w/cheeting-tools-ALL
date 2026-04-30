#pragma once
#ifndef SCREEN_SELECTOR_H
#define SCREEN_SELECTOR_H

#include <windows.h>
#include <vector>

class ScreenSelector {
public:
    ScreenSelector();
    ~ScreenSelector();
    
    // Show overlay and let user select area
    bool SelectArea(RECT& selectedArea);
    
    // Capture the selected area directly to memory
    bool CaptureSelectedArea(const RECT& area, std::vector<BYTE>& imageData);
    
private:
    HWND overlayWindow;
    POINT startPoint;
    POINT endPoint;
    bool isSelecting;
    
    static LRESULT CALLBACK OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void CreateOverlayWindow();
    void ShowOverlay();
    void HideOverlay();
};

#endif // SCREEN_SELECTOR_H
