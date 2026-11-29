#include <string>
#include <regex>
#include <iconv.h>
#include <cstring>
#include <cerrno>
#include <iostream>
#include "text_utils.h"

std::string quoted(std::string str){
    return "\"" + str + "\"";
}

std::string ltrim(const std::string &s) {
    return std::regex_replace(s, std::regex("^\\s+"), std::string(""));
}
 
std::string rtrim(const std::string &s) {
    return std::regex_replace(s, std::regex("\\s+$"), std::string(""));
}
 
std::string trim(const std::string &s) {
    return ltrim(rtrim(s));
}

// Convert GBK bytes to UTF-8. Falls back to input on failure.
std::string gbkToUtf8(const std::string& input) {
    iconv_t cd = iconv_open("UTF-8", "GBK");  //conversion descriptor
    if (cd == (iconv_t)-1) {
        //std::cerr << "iconv_open failed: " << strerror(errno) << " " << input << std::endl;
        return input;
    }

    std::vector<char> inBuf(input.begin(), input.end());
    inBuf.push_back('\0');
    char* inPtr = inBuf.data();
    size_t inBytesLeft = input.size();

    size_t outSize = input.size() * 4 + 1;
    std::vector<char> outBuf(outSize);
    char* outPtr = outBuf.data();
    size_t outBytesLeft = outSize;

    size_t result = iconv(cd, &inPtr, &inBytesLeft, &outPtr, &outBytesLeft);
    if (result == (size_t)-1) {
        std::cerr << "iconv failed: " << strerror(errno) << std::endl;
        iconv_close(cd);
        return input;
    }

    iconv_close(cd);
    return std::string(outBuf.data(), outSize - outBytesLeft);
}
