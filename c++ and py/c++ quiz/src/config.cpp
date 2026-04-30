#include "../include/config.h"
#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <fstream>
#include <sstream>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")

Config::Config() 
    : geminiApiKey(""), 
      ocrApiKey("K88814389788957"), 
      clickThresholdMs(500),
      autoStart(false) {
    Load();
}

Config::~Config() {
    Save();
}

Config& Config::Instance() {
    static Config instance;
    return instance;
}

std::wstring Config::GetConfigPath() {
    wchar_t appDataPath[MAX_PATH];
    SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appDataPath);
    
    std::wstring configDir = std::wstring(appDataPath) + L"\\MCQ_AI";
    CreateDirectoryW(configDir.c_str(), NULL); // Create if not exists
    
    return configDir + L"\\config.ini";
}

bool Config::Load() {
    std::wstring configPath = GetConfigPath();
    
    wchar_t buffer[512];
    
    GetPrivateProfileStringW(L"API", L"GeminiKey", L"", buffer, 512, configPath.c_str());
    int size = WideCharToMultiByte(CP_UTF8, 0, buffer, -1, NULL, 0, NULL, NULL);
    if (size > 0) {
        geminiApiKey.resize(size - 1);
        WideCharToMultiByte(CP_UTF8, 0, buffer, -1, &geminiApiKey[0], size, NULL, NULL);
    }
    
    GetPrivateProfileStringW(L"API", L"OCRKey", L"K88814389788957", buffer, 512, configPath.c_str());
    size = WideCharToMultiByte(CP_UTF8, 0, buffer, -1, NULL, 0, NULL, NULL);
    if (size > 0) {
        ocrApiKey.resize(size - 1);
        WideCharToMultiByte(CP_UTF8, 0, buffer, -1, &ocrApiKey[0], size, NULL, NULL);
    }
    
    clickThresholdMs = GetPrivateProfileIntW(L"Settings", L"ClickThreshold", 500, configPath.c_str());
    autoStart = GetPrivateProfileIntW(L"Settings", L"AutoStart", 0, configPath.c_str()) != 0;
    
    return true;
}

bool Config::Save() {
    std::wstring configPath = GetConfigPath();
    
    std::wstring wGeminiKey(geminiApiKey.begin(), geminiApiKey.end());
    std::wstring wOCRKey(ocrApiKey.begin(), ocrApiKey.end());
    
    WritePrivateProfileStringW(L"API", L"GeminiKey", wGeminiKey.c_str(), configPath.c_str());
    WritePrivateProfileStringW(L"API", L"OCRKey", wOCRKey.c_str(), configPath.c_str());
    
    wchar_t buffer[32];
    _itow_s(clickThresholdMs, buffer, 10);
    WritePrivateProfileStringW(L"Settings", L"ClickThreshold", buffer, configPath.c_str());
    
    WritePrivateProfileStringW(L"Settings", L"AutoStart", autoStart ? L"1" : L"0", configPath.c_str());
    
    return true;
}
