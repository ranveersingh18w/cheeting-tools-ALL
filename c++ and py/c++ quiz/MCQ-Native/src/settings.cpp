#include "../include/settings.h"
#include <windows.h>
#include <shlobj.h>
#include <fstream>
#include <sstream>

Settings::Settings() {
// Default values
answerDisplayDuration = 3000;  // 3 seconds
answerFontSize = 80;

// New simplified settings
answerColorPreset = 2;      // Green by default
answerTransparency = 80;    // 80% opacity
answerPosVertical = 0;      // Top
answerPosHorizontal = 1;    // Center

answerFontName = "Consolas"; // Hacking theme font
useFullScreen = true;
toggleModifiers = MOD_CONTROL | MOD_SHIFT;
toggleKey = 'D';
hideShowModifiers = MOD_CONTROL | MOD_SHIFT;
hideShowKey = 'H';
startMinimized = false;
showStepByStep = true;
    
    // Settings file location
    wchar_t appDataPath[MAX_PATH];
    SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appDataPath);
    
    char appDataPathA[MAX_PATH];
    WideCharToMultiByte(CP_UTF8, 0, appDataPath, -1, appDataPathA, MAX_PATH, NULL, NULL);
    
    settingsFile = std::string(appDataPathA) + "\\MCQ_AI_settings.ini";
}

bool Settings::Load() {
    std::ifstream file(settingsFile);
    if (!file.is_open()) {
        OutputDebugStringA("Settings file not found, using defaults");
        return false;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        size_t pos = line.find('=');
        if (pos == std::string::npos) continue;
        
        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);
        
        // Trim whitespace
        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t") + 1);
        
        // Parse settings
        if (key == "answerDisplayDuration") {
            answerDisplayDuration = std::stoi(value);
        } else if (key == "answerFontSize") {
            answerFontSize = std::stoi(value);
        } else if (key == "answerColorPreset") {
            answerColorPreset = std::stoi(value);
        } else if (key == "answerTransparency") {
            answerTransparency = std::stoi(value);
        } else if (key == "answerPosVertical") {
            answerPosVertical = std::stoi(value);
        } else if (key == "answerPosHorizontal") {
            answerPosHorizontal = std::stoi(value);
        } else if (key == "answerFontName") {
            answerFontName = value;
        } else if (key == "useFullScreen") {
            useFullScreen = (value == "1" || value == "true");
        } else if (key == "toggleKey") {
            toggleKey = value[0];
        } else if (key == "hideShowKey") {
            hideShowKey = value[0];
        } else if (key == "geminiApiKey") {
            geminiApiKey = value;
        } else if (key == "ocrApiKey") {
            ocrApiKey = value;
        } else if (key == "startMinimized") {
            startMinimized = (value == "1" || value == "true");
        } else if (key == "showStepByStep") {
            showStepByStep = (value == "1" || value == "true");
        }
    }
    
    file.close();
    
    char msg[256];
    sprintf_s(msg, "Settings loaded from: %s", settingsFile.c_str());
    OutputDebugStringA(msg);
    
    return true;
}

bool Settings::Save() {
    std::ofstream file(settingsFile);
    if (!file.is_open()) {
        OutputDebugStringA("ERROR: Cannot save settings file");
        return false;
    }
    
    file << "# MCQ AI Assistant Settings\n";
    file << "answerDisplayDuration=" << answerDisplayDuration << "\n";
    file << "answerFontSize=" << answerFontSize << "\n";
    file << "answerColorPreset=" << answerColorPreset << "\n";
    file << "answerTransparency=" << answerTransparency << "\n";
    file << "answerPosVertical=" << answerPosVertical << "\n";
    file << "answerPosHorizontal=" << answerPosHorizontal << "\n";
    file << "answerFontName=" << answerFontName << "\n";
    file << "useFullScreen=" << (useFullScreen ? "1" : "0") << "\n";
    file << "toggleKey=" << (char)toggleKey << "\n";
    file << "hideShowKey=" << (char)hideShowKey << "\n";
    file << "geminiApiKey=" << geminiApiKey << "\n";
    file << "ocrApiKey=" << ocrApiKey << "\n";
    file << "startMinimized=" << (startMinimized ? "1" : "0") << "\n";
    file << "showStepByStep=" << (showStepByStep ? "1" : "0") << "\n";
    
    file.close();
    
    char msg[256];
    sprintf_s(msg, "Settings saved to: %s", settingsFile.c_str());
    OutputDebugStringA(msg);
    
    return true;
}
