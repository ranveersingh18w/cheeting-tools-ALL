#pragma once
#ifndef INPUT_HOOK_H
#define INPUT_HOOK_H

#include <windows.h>

class InputHook {
public:
    InputHook();
    ~InputHook();

    // Initialize the mouse hook
    bool Initialize();
    
    // Start listening for triple-click
    void Start();
    
    // Stop and cleanup
    void Stop();
    
    // Set callback for when triple-click is detected
    void SetTriggerCallback(void(*callback)());

private:
    HHOOK mouseHook;
    static void(*triggerCallback)();
    static DWORD lastClickTime;
    static int clickCount;
    
    // Low-level mouse hook procedure
    static LRESULT CALLBACK MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam);
};

#endif // INPUT_HOOK_H
