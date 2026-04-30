#pragma once
#ifndef BASE64_H
#define BASE64_H

#include <string>
#include <vector>

class Base64 {
public:
    // Encode binary data to base64 string
    static std::string Encode(const std::vector<unsigned char>& data);
    
    // Encode raw bytes to base64 string
    static std::string Encode(const unsigned char* data, size_t length);
    
    // Decode base64 string to binary data (if needed later)
    static std::vector<unsigned char> Decode(const std::string& encoded);
    
private:
    static const std::string base64_chars;
    static inline bool is_base64(unsigned char c);
};

#endif // BASE64_H
