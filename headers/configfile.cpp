#include "configfile.h"

bool ConfigFile::load(const std::string& path) 
{
    std::ifstream file(path);
    if (!file) return false;

    std::string line;
    while (std::getline(file, line)) 
    {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        auto eq = line.find('=');
        if (eq == std::string::npos) continue;  // skip malformed lines

        std::string key = trim(line.substr(0, eq));
        std::string value = trim(line.substr(eq + 1));
        if (!key.empty()) configs[key] = value;
    }
    return true;
}

std::string ConfigFile::get(const std::string& key)
{
    auto it = configs.find(key);
    if (it == configs.end())
        return "";
    return configs.at(key);
}

int ConfigFile::getInt(const std::string& key)
{
    auto it = configs.find(key);
    if (it == configs.end())
        return 0;
    return stoi(configs.at(key));
}
