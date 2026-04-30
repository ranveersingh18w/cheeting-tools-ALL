#include "../include/ocr_processor.h"
#include "../include/json_helper.h"
#include "../include/base64.h"
#include <windows.h>
#include <wininet.h>
#include <gdiplus.h>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

static ULONG_PTR g_gdiplusToken = 0;

OCRProcessor::OCRProcessor() : ocrApiKey("K84502246688957") {
    // Initialize GDI+
    if (g_gdiplusToken == 0) {
        GdiplusStartupInput gdiplusStartupInput;
        GdiplusStartup(&g_gdiplusToken, &gdiplusStartupInput, NULL);
    }
}

OCRProcessor::~OCRProcessor() {}

void OCRProcessor::SetApiKey(const std::string& apiKey) {
    ocrApiKey = apiKey;
}

bool OCRProcessor::ExtractText(const std::string& base64Image, std::string& extractedText) {
    std::string response;
    if (!SendOCRRequest(base64Image, response)) {
        extractedText = "Network Error: Failed to connect to OCR service";
        return false;
    }
    
    if (response.empty()) {
        extractedText = "Error: Empty response from OCR service";
        return false;
    }
    
    return ParseOCRResponse(response, extractedText);
}

bool OCRProcessor::ExtractTextFromFile(const std::wstring& imagePath, std::string& extractedText) {
    // Check if file is JPG
    bool isJPG = (imagePath.find(L".jpg") != std::wstring::npos || 
                  imagePath.find(L".jpeg") != std::wstring::npos);
    
    if (isJPG) {
        // Upload JPG file directly using multipart/form-data
        return UploadFileToOCR(imagePath, extractedText);
    } else {
        // BMP - convert to base64 and send
        std::string base64Image;
        if (!CompressAndEncodeImage(imagePath, base64Image)) {
            extractedText = "Error: Failed to compress image";
            return false;
        }
        
        std::string response;
        if (!SendOCRRequest(base64Image, response)) {
            extractedText = "Network Error: Failed to connect to OCR service";
            return false;
        }
        
        return ParseOCRResponse(response, extractedText);
    }
}

// NEW: Upload file directly to OCR.space (like curl example)
bool OCRProcessor::UploadFileToOCR(const std::wstring& filePath, std::string& extractedText) {
    // Read file
    HANDLE hFile = CreateFileW(filePath.c_str(), GENERIC_READ, FILE_SHARE_READ,
                               NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        extractedText = "Error: Cannot open file";
        return false;
    }
    
    DWORD fileSize = GetFileSize(hFile, NULL);
    std::vector<BYTE> fileData(fileSize);
    DWORD bytesRead;
    ReadFile(hFile, fileData.data(), fileSize, &bytesRead, NULL);
    CloseHandle(hFile);
    
    char debugMsg[1024];
    sprintf_s(debugMsg, "Uploading JPG: %zu KB", fileSize / 1024);
    OutputDebugStringA(debugMsg);
    
    // Create multipart/form-data
    std::string boundary = "----MCQAIBoundary" + std::to_string(GetTickCount());
    std::ostringstream body;
    
    // Add API key field
    body << "--" << boundary << "\r\n";
    body << "Content-Disposition: form-data; name=\"apikey\"\r\n\r\n";
    body << ocrApiKey << "\r\n";
    
    // Add language field
    body << "--" << boundary << "\r\n";
    body << "Content-Disposition: form-data; name=\"language\"\r\n\r\n";
    body << "eng\r\n";
    
    // Add file field
    body << "--" << boundary << "\r\n";
    body << "Content-Disposition: form-data; name=\"file\"; filename=\"image.jpg\"\r\n";
    body << "Content-Type: image/jpeg\r\n\r\n";
    
    std::string bodyStr = body.str();
    std::string footer = "\r\n--" + boundary + "--\r\n";
    
    // Combine: header + file data + footer
    std::vector<BYTE> postData;
    postData.insert(postData.end(), bodyStr.begin(), bodyStr.end());
    postData.insert(postData.end(), fileData.begin(), fileData.end());
    postData.insert(postData.end(), footer.begin(), footer.end());
    
    // Send HTTP request
    HINTERNET hInternet = InternetOpenW(L"MCQ_AI/1.0", 
                                        INTERNET_OPEN_TYPE_PRECONFIG, 
                                        NULL, NULL, 0);
    if (!hInternet) return false;
    
    HINTERNET hConnect = InternetConnectW(hInternet, 
                                          L"api.ocr.space", 
                                          INTERNET_DEFAULT_HTTPS_PORT,
                                          NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        InternetCloseHandle(hInternet);
        return false;
    }
    
    LPCWSTR acceptTypes[] = {L"application/json", NULL};
    HINTERNET hRequest = HttpOpenRequestW(hConnect, L"POST", L"/parse/image",
                                          NULL, NULL, acceptTypes,
                                          INTERNET_FLAG_SECURE | INTERNET_FLAG_NO_CACHE_WRITE,
                                          0);
    
    if (!hRequest) {
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }
    
    // Set Content-Type header
    std::wstring contentType = L"Content-Type: multipart/form-data; boundary=" + 
                               std::wstring(boundary.begin(), boundary.end()) + L"\r\n";
    
    BOOL result = HttpSendRequestW(hRequest, contentType.c_str(), -1, 
                                   (LPVOID)postData.data(), 
                                   postData.size());
    
    if (!result) {
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }
    
    // Read response
    std::string response;
    char buffer[8192];
    DWORD bytesReadResp;
    
    while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesReadResp) && bytesReadResp > 0) {
        response.append(buffer, bytesReadResp);
    }
    
    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    
    sprintf_s(debugMsg, "OCR Response: %zu bytes", response.length());
    OutputDebugStringA(debugMsg);
    
    return ParseOCRResponse(response, extractedText);
}

// NEW: Extract text directly from JPEG data in memory
bool OCRProcessor::ExtractTextFromMemory(const std::vector<BYTE>& jpegData, std::string& extractedText) {
    // Convert JPEG to base64
    std::string base64Image = Base64::Encode(jpegData);
    
    char debugMsg[1024];
    sprintf_s(debugMsg, "Memory JPEG to base64: %zu KB -> %zu KB", jpegData.size() / 1024, base64Image.length() / 1024);
    OutputDebugStringA(debugMsg);
    
    // Use existing ExtractText method with base64
    return ExtractText(base64Image, extractedText);
}


bool OCRProcessor::CompressAndEncodeImage(const std::wstring& imagePath, std::string& base64Output) {
    // Load image
    Bitmap* bitmap = Bitmap::FromFile(imagePath.c_str());
    if (!bitmap || bitmap->GetLastStatus() != Ok) {
        if (bitmap) delete bitmap;
        return false;
    }
    
    UINT width = bitmap->GetWidth();
    UINT height = bitmap->GetHeight();
    
    char debugMsg[1024];
    sprintf_s(debugMsg, "Original: %dx%d", width, height);
    OutputDebugStringA(debugMsg);
    
    // AGGRESSIVE size reduction - target under 800 KB
    // Resize to max 800px on longest side
    UINT maxDimension = 800;
    
    if (width > maxDimension || height > maxDimension) {
        float scale = min((float)maxDimension / width, (float)maxDimension / height);
        width = (UINT)(width * scale);
        height = (UINT)(height * scale);
    }
    
    // Create resized bitmap
    Bitmap* resized = new Bitmap(width, height, PixelFormat24bppRGB);
    Graphics* graphics = Graphics::FromImage(resized);
    graphics->SetInterpolationMode(InterpolationModeHighQualityBicubic);
    graphics->DrawImage(bitmap, 0, 0, width, height);
    delete graphics;
    delete bitmap;
    
    // Save to memory as JPEG with quality 75 (good balance)
    IStream* stream = NULL;
    CreateStreamOnHGlobal(NULL, TRUE, &stream);
    
    CLSID jpegClsid;
    GetEncoderClsid(L"image/jpeg", &jpegClsid);
    
    // JPEG quality 75 - like paste.photos
    EncoderParameters encoderParams;
    encoderParams.Count = 1;
    encoderParams.Parameter[0].Guid = EncoderQuality;
    encoderParams.Parameter[0].Type = EncoderParameterValueTypeLong;
    encoderParams.Parameter[0].NumberOfValues = 1;
    ULONG quality = 75;
    encoderParams.Parameter[0].Value = &quality;
    
    resized->Save(stream, &jpegClsid, &encoderParams);
    delete resized;
    
    // Get data from stream
    HGLOBAL hGlobal;
    GetHGlobalFromStream(stream, &hGlobal);
    SIZE_T size = GlobalSize(hGlobal);
    void* data = GlobalLock(hGlobal);
    
    // Convert to base64
    std::vector<BYTE> imageData((BYTE*)data, (BYTE*)data + size);
    base64Output = Base64::Encode(imageData);
    
    GlobalUnlock(hGlobal);
    stream->Release();
    
    sprintf_s(debugMsg, "Compressed: %dx%d ? %zu KB JPEG ? %zu KB base64", 
              width, height, size / 1024, base64Output.length() / 1024);
    OutputDebugStringA(debugMsg);
    
    return true;
}

int OCRProcessor::GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0;
    UINT size = 0;
    
    GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    
    ImageCodecInfo* pImageCodecInfo = (ImageCodecInfo*)(malloc(size));
    if (pImageCodecInfo == NULL) return -1;
    
    GetImageEncoders(num, size, pImageCodecInfo);
    
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            free(pImageCodecInfo);
            return j;
        }
    }
    
    free(pImageCodecInfo);
    return -1;
}

// Helper for URL encoding
std::string UrlEncode(const std::string& value) {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex;

    for (char c : value) {
        if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
            continue;
        }
        escaped << std::uppercase;
        escaped << '%' << std::setw(2) << int((unsigned char)c);
        escaped << std::nouppercase;
    }

    return escaped.str();
}

bool OCRProcessor::SendOCRRequest(const std::string& base64Image, std::string& response) {
    HINTERNET hInternet = InternetOpenW(L"MCQ_AI/1.0", 
                                        INTERNET_OPEN_TYPE_PRECONFIG, 
                                        NULL, NULL, 0);
    if (!hInternet) return false;
    
    HINTERNET hConnect = InternetConnectW(hInternet, 
                                          L"api.ocr.space", 
                                          INTERNET_DEFAULT_HTTPS_PORT,
                                          NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        InternetCloseHandle(hInternet);
        return false;
    }
    
    // POST data
    std::ostringstream postData;
    postData << "apikey=" << ocrApiKey 
             << "&base64Image=data:image/jpeg;base64," << UrlEncode(base64Image)
             << "&OCREngine=2"
             << "&scale=true";
    
    std::string postDataStr = postData.str();
    
    LPCWSTR acceptTypes[] = {L"application/json", NULL};
    HINTERNET hRequest = HttpOpenRequestW(hConnect, L"POST", L"/parse/image",
                                          NULL, NULL, acceptTypes,
                                          INTERNET_FLAG_SECURE | INTERNET_FLAG_NO_CACHE_WRITE,
                                          0);
    
    if (!hRequest) {
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return false;
    }
    
    LPCWSTR headers = L"Content-Type: application/x-www-form-urlencoded\r\n";
    
    BOOL result = HttpSendRequestW(hRequest, headers, -1, 
                                   (LPVOID)postDataStr.c_str(), 
                                   postDataStr.length());
    
    if (result) {
        char buffer[8192];
        DWORD bytesRead;
        response.clear();
        
        while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
            response.append(buffer, bytesRead);
        }
    }
    
    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    
    return result;
}

bool OCRProcessor::ParseOCRResponse(const std::string& jsonResponse, std::string& text) {
    text = JSONHelper::ParseOCRResponse(jsonResponse);
    
    if (text.find("OCR Error:") == 0) {
        return false;
    }
    
    return !text.empty();
}

