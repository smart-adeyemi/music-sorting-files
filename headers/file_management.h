#ifndef FILE_MANAGEMENT
#define FILE_MANAGEMENT

#include <vector>
#include <string>
#include <filesystem>

bool cleanName(
    const std::vector<std::string> &remove,
    const std::filesystem::path &file_path,
    const std::filesystem::path &dir_path
);

#endif