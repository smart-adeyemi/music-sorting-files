#ifndef LOGFILE_H
#define LOGFILE_H

#include <atomic>
#include <mutex>
#include <string>
#include <filesystem>
#include <fstream>

class LogFile{
    public:
        LogFile(const std::filesystem::path &name) {
            location = name;
            std::ofstream log_file(name);
            log_file.clear();
            log_file.close();
        };
        void addLogs(const std::string &log, bool newline = true);
        void clear();
        void delete_file();
        
    private:
        std::filesystem::path location;
        std::string logs;
        std::mutex edit_lock;
};

#endif