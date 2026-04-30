#pragma once
#ifndef CONFIG_H
#define CONFIG_H

#include <string>

class Config {
public:
    static Config& Instance();

    // Load config from file
    bool Load();
    
    // Save config to file
    bool Save();
    
    // Getters
    std::string GetGeminiApiKey() const { return geminiApiKey; }
    std::string GetOCRApiKey() const { return ocrApiKey; }
    int GetClickThresholdMs() const { return clickThresholdMs; }
    bool IsAutoStartEnabled() const { return autoStart; }
    
    // Setters
    void SetGeminiApiKey(const std::string& key) { geminiApiKey = key; }
    void SetOCRApiKey(const std::string& key) { ocrApiKey = key; }
    void SetClickThresholdMs(int ms) { clickThresholdMs = ms; }
    void SetAutoStart(bool enable) { autoStart = enable; }

private:
    Config();
    ~Config();
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;

    std::string geminiApiKey;
    std::string ocrApiKey;
    int clickThresholdMs;
    bool autoStart;
    
    std::wstring GetConfigPath();
};

#endif // CONFIG_H
