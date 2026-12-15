#ifndef TEXT_UTILS_H
#define TEXT_UTILS_H

#include <string>
#include <vector>

std::string quoted(const std::string& s);
std::string ltrim(const std::string& s);
std::string rtrim(const std::string& s);
std::string trim(const std::string& s);
std::vector<std::string> split(std::string s, const std::string& delimiter);
std::string gbkToUtf8(const std::string& input);
std::string remove_str(const std::string &s, const std::string remove);
template<typename T>
int ci_find_substr( const T& str1, const T& str2, 
                    const std::locale& loc = std::locale() );

#include "ci_find_substr.tpp"
#endif