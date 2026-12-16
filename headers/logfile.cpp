#include <atomic>
#include <mutex>
#include <string>
#include <filesystem>
#include <fstream>
#include "logfile.h"

void LogFile::addLogs(const std::string &log, bool newline)
{
    edit_lock.lock();
    std::ofstream log_file(location, std::ios_base::app | std::ios_base::out);
    if (newline)
        log_file << log << std::endl;
    else
        log_file << log;
    log_file.close();
    edit_lock.unlock();
}

void LogFile::clear()
{
    edit_lock.lock();
    std::ofstream log_file(location);
    log_file.clear();
    log_file.close();
    edit_lock.unlock();
}

void LogFile::delete_file()
{
    edit_lock.lock();
    std::filesystem::remove(location);
    edit_lock.unlock();
}