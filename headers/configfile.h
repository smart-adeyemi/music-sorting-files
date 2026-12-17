#include <string>
#include "text_utils.h"
#include <fstream>
#include <unordered_map>
#include <algorithm>

class ConfigFile {
public:
    bool load(const std::string& path);
    std::string get(const std::string& key);
    int getInt(const std::string& key);

private:
    std::unordered_map<std::string, std::string> configs;
};