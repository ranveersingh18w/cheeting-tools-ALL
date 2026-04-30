#pragma once
#ifndef HOTKEY_MANAGER_H
#define HOTKEY_MANAGER_H

#include <windows.h>

class HotkeyManager {
public:
    HotkeyManager();
    ~HotkeyManager();
    
    // Register hotkeys
    bool RegisterToggleHotkey(HWND hwnd, UINT modifiers = MOD_CONTROL | MOD_SHIFT, UINT vk = 'D');
    bool RegisterHideShowHotkey(HWND hwnd, UINT modifiers = MOD_CONTROL | MOD_SHIFT, UINT vk = 'H');
    bool RegisterF9ToggleHotkey(HWND hwnd); // F9 to toggle capture on/off
    
    // Unregister all hotkeys
    void UnregisterAll(HWND hwnd);
    
    // Hotkey IDs
    static const int HOTKEY_TOGGLE = 1;
    static const int HOTKEY_HIDESHOW = 2;
    static const int HOTKEY_F9_TOGGLE = 3;
    
private:
    bool toggleRegistered;
    bool hideShowRegistered;
    bool f9ToggleRegistered;
};

#endif // HOTKEY_MANAGER_H
