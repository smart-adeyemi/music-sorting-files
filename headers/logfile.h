#ifndef LOGFILE_H
#define LOGFILE_H

#include <atomic>
#include <mutex>
#include <string>
#include <filesystem>
#include <fstream>

class LogFile{
    public:
        LogFile();
        LogFile(const std::filesystem::path &name);
        void addLogs(const std::string &log, bool newline = true);
        void clear();
        void delete_file();
        void setLocation(const std::filesystem::path &name);
        std::filesystem::path getLocation();
        
    private:
        std::filesystem::path location;
        std::string logs;
        std::mutex edit_lock;
};

#endif