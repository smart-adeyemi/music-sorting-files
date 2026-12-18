#include <atomic>
#include <mutex>
#include <string>
#include <filesystem>
#include <fstream>
#include "logfile.h"

LogFile::LogFile(){
    location = "";
}

LogFile::LogFile(const std::filesystem::path &name) {
    std::ofstream log_file(name);
    if (log_file)
    {
        location = name;
        log_file.clear();
        log_file.close();
    }
};

void LogFile::addLogs(const std::string &log, bool newline)
{
    if (location.empty())
        return;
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
    if (location.empty())
        return;
    edit_lock.lock();
    std::ofstream log_file(location);
    log_file.clear();
    log_file.close();
    edit_lock.unlock();
}

void LogFile::delete_file()
{
    if (location.empty())
        return;
    edit_lock.lock();
    std::filesystem::remove(location);
    location = "";
    edit_lock.unlock();
}

void LogFile::setLocation(const std::filesystem::path &name)
{
    location = name;
    std::ofstream log_file(name);
    log_file.clear();
    log_file.close();
}

std::filesystem::path LogFile::getLocation()
{
    return location;
}