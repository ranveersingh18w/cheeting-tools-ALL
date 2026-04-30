#include "../include/json_helper.h"
#include <sstream>

std::string JSONHelper::GetString(const std::string& json, const std::string& key) {
    // Find the key
    std::string searchKey = "\"" + key + "\":";
    size_t pos = json.find(searchKey);
    if (pos == std::string::npos) return "";
    
    pos += searchKey.length();
    
    // Skip whitespace
    while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\t')) pos++;
    
    // Check if it's a string value
    if (pos >= json.length() || json[pos] != '\"') return "";
    pos++; // Skip opening quote
    
    // Find closing quote (handle escaped quotes)
    size_t endPos = pos;
    while (endPos < json.length()) {
        if (json[endPos] == '\"' && (endPos == 0 || json[endPos - 1] != '\\')) {
            break;
        }
        endPos++;
    }
    
    if (endPos >= json.length()) return "";
    
    std::string value = json.substr(pos, endPos - pos);
    
    // Unescape common sequences
    size_t index = 0;
    while ((index = value.find("\\n", index)) != std::string::npos) {
        value.replace(index, 2, "\n");
        index += 1;
    }
    index = 0;
    while ((index = value.find("\\r", index)) != std::string::npos) {
        value.replace(index, 2, "\r");
        index += 1;
    }
    index = 0;
    while ((index = value.find("\\\"", index)) != std::string::npos) {
        value.replace(index, 2, "\"");
        index += 1;
    }
    
    return value;
}

std::string JSONHelper::BuildObject(const std::map<std::string, std::string>& pairs) {
    std::ostringstream json;
    json << "{";
    
    bool first = true;
    for (const auto& pair : pairs) {
        if (!first) json << ",";
        json << "\"" << pair.first << "\":\"" << pair.second << "\"";
        first = false;
    }
    
    json << "}";
    return json.str();
}

std::string JSONHelper::BuildGeminiRequest(const std::string& text) {
    // Escape quotes in text
    std::string escapedText = text;
    size_t pos = 0;
    while ((pos = escapedText.find("\"", pos)) != std::string::npos) {
        escapedText.replace(pos, 1, "\\\"");
        pos += 2;
    }
    
    // Escape newlines
    pos = 0;
    while ((pos = escapedText.find("\n", pos)) != std::string::npos) {
        escapedText.replace(pos, 1, "\\n");
        pos += 2;
    }
    
    std::ostringstream json;
    json << "{"
         << "\"contents\":[{"
         << "\"parts\":[{"
         << "\"text\":\"Analyze this multiple choice question step-by-step and provide ONLY the answer letter (A, B, C, or D).\\n\\nThink through each option carefully, then respond with just one letter.\\n\\nQuestion:\\n"
         << escapedText << "\\n\\nAnswer (single letter only):\""
         << "}]"
         << "}]"
         << "}";
    
    return json.str();
}

std::string JSONHelper::ParseGeminiResponse(const std::string& json) {
    // Try to find "text" field in the response
    std::string text = GetString(json, "text");
    
    if (text.empty()) {
        // Try alternative path
        size_t pos = json.find("\"text\"");
        if (pos != std::string::npos) {
            text = GetString(json.substr(pos), "text");
        }
        if (text.empty()) {
            return "Error: Could not parse Gemini response";
        }
    }
    
    // Extract answer
    // Wait... we need to access "candidates" -> "content" -> "parts" -> "text"
    // The current GetString assumes a flat structure or specific search
    
    // Find "text" inside "parts"
    std::string textValue;
    size_t partsPos = json.find("\"parts\"");
    if (partsPos != std::string::npos) {
        size_t textPos = json.find("\"text\"", partsPos);
        if (textPos != std::string::npos) {
            textValue = GetString(json.substr(textPos), "text");
        }
    }

    if (textValue.empty()) {
        // Fallback or error
         return "Error: Could not parse Gemini response"; 
    }
    
    text = textValue;
    
    // Extract ONLY the option letter (A, B, C, D, or E)
    // Remove leading/trailing whitespace
    size_t start = text.find_first_not_of(" \t\n\r");
    if (start != std::string::npos) {
        text = text.substr(start);
    }
    
    // Find first letter that matches A-E
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (c >= 'A' && c <= 'E') {
            return std::string(1, c); // Return just the letter
        }
        if (c >= 'a' && c <= 'e') {
            return std::string(1, toupper(c)); // Return uppercase
        }
    }
    
    // If no valid option found, return first character (fallback)
    if (!text.empty()) {
        char c = toupper(text[0]);
        if (c >= 'A' && c <= 'E') {
            return std::string(1, c);
        }
    }
    
    return text; // Return as-is if no option letter found
}

std::string JSONHelper::ParseOCRResponse(const std::string& json) {
    // First check if there's an error
    std::string isError = GetString(json, "IsErroredOnProcessing");
    if (isError == "true" || isError == "True") {
        std::string errorMsg = GetString(json, "ErrorMessage");
        return "OCR Error: " + (errorMsg.empty() ? "Unknown error" : errorMsg);
    }
    
    // Get parsed text
    std::string parsedText = GetString(json, "ParsedText");
    
    // Clean up \r\n sequences
    size_t pos = 0;
    while ((pos = parsedText.find("\\r\\n", pos)) != std::string::npos) {
        parsedText.replace(pos, 4, "\n");
        pos += 1;
    }
    
    return parsedText;
}
