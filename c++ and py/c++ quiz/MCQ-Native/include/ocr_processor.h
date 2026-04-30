#pragma once
#ifndef OCR_PROCESSOR_H
#define OCR_PROCESSOR_H

#include <string>
#include <vector>
#include <windows.h>
#include <gdiplus.h>

class OCRProcessor {
public:
    OCRProcessor();
    ~OCRProcessor();

    // Extract text from base64 image
    bool ExtractText(const std::string& base64Image, std::string& extractedText);
    
    // Extract text from image file (with compression)
    bool ExtractTextFromFile(const std::wstring& imagePath, std::string& extractedText);
    
    // NEW: Extract text directly from memory (no file saving!)
    bool ExtractTextFromMemory(const std::vector<BYTE>& jpegData, std::string& extractedText);
    
    // Set OCR API key
    void SetApiKey(const std::string& apiKey);

private:
    std::string ocrApiKey;
    
    // Upload file directly to OCR.space
    bool UploadFileToOCR(const std::wstring& filePath, std::string& extractedText);
    
    // Compress and encode image to base64
    bool CompressAndEncodeImage(const std::wstring& imagePath, std::string& base64Output);
    
    // Get JPEG encoder CLSID
    int GetEncoderClsid(const WCHAR* format, CLSID* pClsid);
    
    // Send OCR request
    bool SendOCRRequest(const std::string& base64Image, std::string& response);
    
    // Parse response
    bool ParseOCRResponse(const std::string& jsonResponse, std::string& text);
};

#endif // OCR_PROCESSOR_H
