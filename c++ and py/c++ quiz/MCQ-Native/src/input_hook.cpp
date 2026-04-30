#include "../include/input_hook.h"
#include <chrono>

// Static member initialization
void(*InputHook::triggerCallback)() = nullptr;
DWORD InputHook::lastClickTime = 0;
int InputHook::clickCount = 0;

constexpr int TRIPLE_CLICK_THRESHOLD_MS = 500;

InputHook::InputHook() : mouseHook(nullptr) {}

InputHook::~InputHook() {
    Stop();
}

bool InputHook::Initialize() {
    return true;
}

void InputHook::Start() {
    // Install low-level mouse hook (WH_MOUSE_LL)
    mouseHook = SetWindowsHookEx(WH_MOUSE_LL, MouseHookProc, NULL, 0);
    if (!mouseHook) {
        MessageBoxW(NULL, L"Failed to install mouse hook!", L"Error", MB_OK | MB_ICONERROR);
    }
}

void InputHook::Stop() {
    if (mouseHook) {
        UnhookWindowsHookEx(mouseHook);
        mouseHook = nullptr;
    }
}

void InputHook::SetTriggerCallback(void(*callback)()) {
    triggerCallback = callback;
}

LRESULT CALLBACK InputHook::MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0 && wParam == WM_LBUTTONDOWN) {
        DWORD currentTime = GetTickCount();
        
        // Check if click is within threshold
        if (currentTime - lastClickTime < TRIPLE_CLICK_THRESHOLD_MS) {
            clickCount++;
            
            // Triple-click detected!
            if (clickCount >= 2) { // 0->1->2 = third click
                if (triggerCallback) {
                    // Call callback immediately - NO SLEEP to prevent mouse lag!
                    triggerCallback();
                }
                clickCount = 0; // Reset
            }
        } else {
            clickCount = 0; // Reset if too slow
        }
        
        lastClickTime = currentTime;
    }
    
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}
