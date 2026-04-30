#include "../include/hotkey_manager.h"
#include <stdio.h>

HotkeyManager::HotkeyManager() : toggleRegistered(false), hideShowRegistered(false), f9ToggleRegistered(false) {}

HotkeyManager::~HotkeyManager() {}

bool HotkeyManager::RegisterToggleHotkey(HWND hwnd, UINT modifiers, UINT vk) {
    if (toggleRegistered) {
        UnregisterHotKey(hwnd, HOTKEY_TOGGLE);
    }
    
    toggleRegistered = RegisterHotKey(hwnd, HOTKEY_TOGGLE, modifiers, vk);
    
    if (toggleRegistered) {
        char msg[256];
        sprintf_s(msg, "Hotkey registered: Ctrl+Shift+%c for Toggle", (char)vk);
        OutputDebugStringA(msg);
    } else {
        OutputDebugStringA("ERROR: Failed to register toggle hotkey");
    }
    
    return toggleRegistered;
}

bool HotkeyManager::RegisterHideShowHotkey(HWND hwnd, UINT modifiers, UINT vk) {
    if (hideShowRegistered) {
        UnregisterHotKey(hwnd, HOTKEY_HIDESHOW);
    }
    
    hideShowRegistered = RegisterHotKey(hwnd, HOTKEY_HIDESHOW, modifiers, vk);
    
    if (hideShowRegistered) {
        char msg[256];
        sprintf_s(msg, "Hotkey registered: Ctrl+Shift+%c for Hide/Show", (char)vk);
        OutputDebugStringA(msg);
    } else {
        OutputDebugStringA("ERROR: Failed to register hide/show hotkey");
    }
    
    return hideShowRegistered;
}

bool HotkeyManager::RegisterF9ToggleHotkey(HWND hwnd) {
    if (f9ToggleRegistered) {
        UnregisterHotKey(hwnd, HOTKEY_F9_TOGGLE);
    }
    
    f9ToggleRegistered = RegisterHotKey(hwnd, HOTKEY_F9_TOGGLE, 0, VK_F9); // No modifiers, just F9
    
    if (f9ToggleRegistered) {
        OutputDebugStringA("Hotkey registered: F9 for Toggle Capture");
    } else {
        OutputDebugStringA("ERROR: Failed to register F9 hotkey");
    }
    
    return f9ToggleRegistered;
}

void HotkeyManager::UnregisterAll(HWND hwnd) {
    if (toggleRegistered) {
        UnregisterHotKey(hwnd, HOTKEY_TOGGLE);
        toggleRegistered = false;
    }
    
    if (hideShowRegistered) {
        UnregisterHotKey(hwnd, HOTKEY_HIDESHOW);
        hideShowRegistered = false;
    }
    
    if (f9ToggleRegistered) {
        UnregisterHotKey(hwnd, HOTKEY_F9_TOGGLE);
        f9ToggleRegistered = false;
    }
}
