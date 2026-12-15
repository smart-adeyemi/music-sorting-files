#include <vector>
#include <string>
#include <filesystem>
#include "text_utils.h"

bool cleanName(
    const std::vector<std::string> &remove,
    const std::filesystem::path &file_path,
    const std::filesystem::path &dir_path
)
{
    std::string filename = file_path.filename();
    std::string new_name = filename;
    for (int r = 0; r < remove.size(); r++)
    {
        new_name = remove_str(new_name, remove[r]);
    }
    if (filename != new_name)
    {
        std::filesystem::rename(file_path, (dir_path / new_name));
        return true;
    }
    return false;
}