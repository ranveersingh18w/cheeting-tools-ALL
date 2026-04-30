#pragma once
#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <string>

class APIClient {
public:
    APIClient();
    ~APIClient();

    // Send text to Gemini API and get answer
    bool AnalyzeQuestion(const std::string& questionText, std::string& answer);
    
    // Set Gemini API key
    void SetApiKey(const std::string& apiKey);

private:
    std::string geminiApiKey;
    
    // Make HTTPS request to Gemini API
    bool SendGeminiRequest(const std::string& text, std::string& response);
    
    // Parse Gemini JSON response
    bool ParseGeminiResponse(const std::string& jsonResponse, std::string& answer);
    
    // Helper: Make HTTP POST request
    bool HttpPost(const std::wstring& server, const std::wstring& endpoint, 
                  const std::string& postData, std::string& response);
};

#endif // API_CLIENT_H
