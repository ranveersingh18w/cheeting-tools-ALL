#pragma once
#ifndef ANSWER_OVERLAY_H
#define ANSWER_OVERLAY_H

#include <windows.h>
#include <string>

class AnswerOverlay {
public:
    AnswerOverlay();
    ~AnswerOverlay();
    
    // Show answer overlay for specified duration
    void ShowAnswer(const std::string& answer, int durationMs = 3000);
    
    // Hide overlay immediately
    void Hide();
    
    // Set display duration
    void SetDisplayDuration(int durationMs);
    
    // Set answer appearance
    void SetFontSize(int size);
    void SetPosition(int x, int y);
    void SetSize(int width, int height);
    void SetBackgroundColor(int r, int g, int b);
    void SetTransparency(int alpha); // 0-100%
    void SetFontName(const std::string& fontName);
    
    // Get current settings
    void GetPosition(int& x, int& y);
    void GetSize(int& width, int& height);
    
private:
HWND overlayWindow;
int displayDuration;
HANDLE hideTimer;
    
// Customization settings
int fontSize;
int posX, posY;
int width, height;
int colorR, colorG, colorB;
int transparency; // 0-100%
std::string fontName;
    
// Dragging support
bool isDragging;
POINT dragStartPoint;
    
static LRESULT CALLBACK OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
static DWORD WINAPI HideTimerThread(LPVOID param);
    
    void CreateOverlayWindow();
    void UpdateAnswer(const std::string& answer);
};

#endif // ANSWER_OVERLAY_H
