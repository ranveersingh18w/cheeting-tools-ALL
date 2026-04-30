#include "../include/api_client.h"
#include "../include/json_helper.h"
#include <windows.h>
#include <wininet.h>
#include <sstream>

#pragma comment(lib, "wininet.lib")

APIClient::APIClient() : geminiApiKey("") {}

APIClient::~APIClient() {}

void APIClient::SetApiKey(const std::string& apiKey) {
    geminiApiKey = apiKey;
}

bool APIClient::AnalyzeQuestion(const std::string& questionText, std::string& answer) {
    char debugMsg[2048];
    sprintf_s(debugMsg, "Gemini: Analyzing question (%zu chars)", questionText.length());
    OutputDebugStringA(debugMsg);
    
    std::string response;
    if (!SendGeminiRequest(questionText, response)) {
        OutputDebugStringA("ERROR: Failed to send Gemini request");
        answer = "Network error contacting Gemini API";
        return false;
    }
    
    sprintf_s(debugMsg, "Gemini: Response received (%zu bytes)", response.length());
    OutputDebugStringA(debugMsg);
    
    // Log first 500 chars of response
    sprintf_s(debugMsg, "Gemini Response: %.500s", response.c_str());
    OutputDebugStringA(debugMsg);
    
    if (!ParseGeminiResponse(response, answer)) {
        OutputDebugStringA("ERROR: Failed to parse Gemini response");
        return false;
    }
    
    return true;
}

bool APIClient::SendGeminiRequest(const std::string& text, std::string& response) {
    std::string postData = JSONHelper::BuildGeminiRequest(text);
    
    std::wostringstream endpoint;
    // FIXED: Using gemini-2.5-flash (working model from your curl test)
    endpoint << L"/v1beta/models/gemini-2.5-flash:generateContent?key=";
    std::wstring wApiKey(geminiApiKey.begin(), geminiApiKey.end());
    endpoint << wApiKey;
    
    char debugMsg[1024];
    sprintf_s(debugMsg, "Using Gemini 2.5 Flash model");
    OutputDebugStringA(debugMsg);
    
    return HttpPost(L"generativelanguage.googleapis.com", 
                    endpoint.str(), 
                    postData, 
                    response);
}

bool APIClient::ParseGeminiResponse(const std::string& jsonResponse, std::string& answer) {
    answer = JSONHelper::ParseGeminiResponse(jsonResponse);
    
    if (answer.find("Error:") == 0) {
        return false;
    }
    
    return !answer.empty();
}

bool APIClient::HttpPost(const std::wstring& server, const std::wstring& endpoint, 
                     const std::string& postData, std::string& response) {
char debugMsg[2048];  // FIXED: Increased from 512 to 2048 to prevent buffer overflow
sprintf_s(debugMsg, 2048, "HTTP POST to: %S%S", server.c_str(), endpoint.c_str());
OutputDebugStringA(debugMsg);
sprintf_s(debugMsg, 2048, "POST data size: %zu bytes", postData.length());
OutputDebugStringA(debugMsg);
    
    HINTERNET hInternet = InternetOpenW(L"MCQ_AI/1.0", 
                                        INTERNET_OPEN_TYPE_PRECONFIG, 
                                        NULL, NULL, 0);
    if (!hInternet) {
        sprintf_s(debugMsg, 2048, "ERROR: InternetOpen failed: %lu", GetLastError());
        OutputDebugStringA(debugMsg);
        return false;
    }
    
    HINTERNET hConnect = InternetConnectW(hInternet, 
                                          server.c_str(), 
                                          INTERNET_DEFAULT_HTTPS_PORT,
                                          NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        sprintf_s(debugMsg, 2048, "ERROR: InternetConnect failed: %lu", GetLastError());
        OutputDebugStringA(debugMsg);
        InternetCloseHandle(hInternet);
        return false;
    }
    
    LPCWSTR acceptTypes[] = {L"application/json", NULL};
    HINTERNET hRequest = HttpOpenRequestW(hConnect, L"POST", endpoint.c_str(),
                                          NULL, NULL, acceptTypes,
                                          INTERNET_FLAG_SECURE | INTERNET_FLAG_NO_CACHE_WRITE,
                                          0);
    
    if (!hRequest) {
        sprintf_s(debugMsg, 2048, "ERROR: HttpOpenRequest failed: %lu", GetLastError());
        OutputDebugStringA(debugMsg);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }
    
    // FIXED: Add User-Agent header (matching your working curl command)
    std::wstring headers = L"Content-Type: application/json\r\nUser-Agent: Mozilla/5.0\r\n";
    
    BOOL result = HttpSendRequestW(hRequest, headers.c_str(), -1, 
                                   (LPVOID)postData.c_str(), 
                                   postData.length());
    
    if (!result) {
        sprintf_s(debugMsg, 2048, "ERROR: HttpSendRequest failed: %lu", GetLastError());
        OutputDebugStringA(debugMsg);
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }
    
    // Check HTTP status
    DWORD statusCode = 0;
    DWORD statusCodeSize = sizeof(statusCode);
    HttpQueryInfoW(hRequest, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER,
                   &statusCode, &statusCodeSize, NULL);
    sprintf_s(debugMsg, 2048, "HTTP Status: %lu", statusCode);
    OutputDebugStringA(debugMsg);
    
    if (statusCode != 200) {
        sprintf_s(debugMsg, 2048, "ERROR: HTTP Status %lu (not 200 OK)", statusCode);
        OutputDebugStringA(debugMsg);
    }
    
    // Read response
    char buffer[8192];
    DWORD bytesRead;
    response.clear();
    
    while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
        response.append(buffer, bytesRead);
    }
    
    sprintf_s(debugMsg, 2048, "Response received: %zu bytes", response.length());
    OutputDebugStringA(debugMsg);
    
    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    
    return (statusCode == 200 && !response.empty());
}
