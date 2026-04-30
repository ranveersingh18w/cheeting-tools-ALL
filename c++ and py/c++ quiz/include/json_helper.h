#pragma once
#ifndef JSON_HELPER_H
#define JSON_HELPER_H

#include <string>
#include <map>
#include <vector>

// Simple JSON parser for our needs
class JSONHelper {
public:
    // Extract string value from JSON
    static std::string GetString(const std::string& json, const std::string& key);
    
    // Build simple JSON object
    static std::string BuildObject(const std::map<std::string, std::string>& pairs);
    
    // Build Gemini API request
    static std::string BuildGeminiRequest(const std::string& text);
    
    // Parse Gemini response
    static std::string ParseGeminiResponse(const std::string& json);
    
    // Parse OCR response
    static std::string ParseOCRResponse(const std::string& json);
};

#endif // JSON_HELPER_H
