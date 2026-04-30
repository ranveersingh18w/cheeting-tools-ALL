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
    
    // Simplified color selection (0=Red, 1=Blue, 2=Green, 3=Black, 4=White, 5=Yellow)
    int answerColorPreset;      // Color preset index
    int answerTransparency;     // Transparency 0-100% (default: 80)
    
    // Simplified position (0=Top, 1=Mid, 2=Bottom) + (0=Left, 1=Center, 2=Right)
    int answerPosVertical;      // Vertical position
    int answerPosHorizontal;    // Horizontal position
    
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
