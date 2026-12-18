#include <string>
#include <regex>
#include <iconv.h>
#include <cstring>
#include <cerrno>
#include <iostream>
#include "text_utils.h"
#include <locale>
#include <algorithm>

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

std::string remove_str(const std::string &s, const std::string remove) {
    if (s.find(remove) != std::string::npos)
    {
        std::string res = s;
        res.erase(res.find(remove), remove.length());
        return res;
    }
    return s;
}

// Source - https://stackoverflow.com/a/14266139
// Posted by Vincenzo Pii, modified by community. See post 'Timeline' for change history
// Retrieved 2026-12-14, License - CC BY-SA 4.0

std::vector<std::string> split(std::string s, const std::string& delimiter) {
    std::vector<std::string> tokens;
    size_t pos = 0;
    std::string token;
    while ((pos = s.find(delimiter)) != std::string::npos) {
        token = s.substr(0, pos);
        tokens.push_back(token);
        s.erase(0, pos + delimiter.length());
    }
    tokens.push_back(s);

    return tokens;
}

// Convert GBK bytes to UTF-8. Falls back to input on failure.
std::string gbkToUtf8(const std::string& input) {
    iconv_t cd = iconv_open("UTF-8", "GB18030");  //conversion descriptor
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
        //std::cerr << "iconv failed: " << strerror(errno) << std::endl;
        iconv_close(cd);
        return input;
    }

    iconv_close(cd);
    return std::string(outBuf.data(), outSize - outBytesLeft);
}



