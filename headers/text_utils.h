#ifndef TEST_UTILS_H
#define TEXT_UTILS_H

#include <string>

std::string quoted(const std::string& s);
std::string ltrim(const std::string& s);
std::string rtrim(const std::string& s);
std::string trim(const std::string& s);
std::string gbkToUtf8(const std::string& input);

#endif