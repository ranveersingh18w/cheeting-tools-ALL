#pragma once
#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>

class Settings {
public:
    Settings();
    
    // Load settings from file
    bool Load();
    
    // Save settings to file
    bool Save();
    
    // Answer overlay settings
    int answerDisplayDuration;  // milliseconds (default: 3000)
    int answerFontSize;         // Font size (default: 80)
    int answerPosX;             // X position (default: 20)
    int answerPosY;             // Y position (default: 20)
    int answerWidth;            // Width (default: 150)
    int answerHeight;           // Height (default: 150)
    int answerColorR;           // Background color Red (default: 0)
    int answerColorG;           // Background color Green (default: 200)
    int answerColorB;           // Background color Blue (default: 0)
    std::string answerFontName; // Font name (default: "Arial")
    
    // Screenshot settings
    bool useFullScreen;  // true = full screen, false = cursor area
    
    // Hotkey settings
    unsigned int toggleModifiers;  // MOD_CONTROL | MOD_SHIFT
    unsigned int toggleKey;        // 'D'
    unsigned int hideShowModifiers;
    unsigned int hideShowKey;      // 'H'
    
    // API Keys
    std::string geminiApiKey;
    std::string ocrApiKey;
    
    // UI settings
    bool startMinimized;
    bool showStepByStep;
    
private:
    std::string settingsFile;
};

#endif // SETTINGS_H
