#ifndef AUDIOPROCESSOR_H
#define AUDIOPROCESSOR_H

#include <atomic>
#include <mutex>
#include <string>
#include <filesystem>
#include <vector>
#include "logfile.h"

class AudioProcessor{
    public:
        AudioProcessor(){};
        int getCount(){ return count.load(); };
         void YoKaze(
            const std::string &file,
            const std::string &album,
            const std::string &genre,
            const std::string &output_folder
        );

        void processFile(
            const std::string &file,
            const int tracknumber,
            const std::string &album,
            const std::string &artist,
            const std::string &genre,
            const std::string &title,
            bool title_flag,
            const std::string &output_path
        );
       
        std::string getProcessLogs(){ return process_logs; };
        std::string getYoKazeLogs(){ return yo_kaze_logs; };

        void makeLogFile(
            std::string dir_location="",
            std::string start="",
            std::string end=""
        );
        void makeYoKazeLogFile(
            std::string dir_location="",
            std::string start="",
            std::string end=""
        );
        
        void CopyFilter (
            const std::string &file,
            const std::string &output_dir,
            const std::string &copy_dir
        );

        void addLogFile(LogFile * file){
            log_file = file;
        };
        void addLog(
            const std::string &log,
            bool newline = true){
            log_file->addLogs(log, newline);
        };

        void addCsvLog(
            const std::filesystem::path &file,
            LogFile * csv
        );


    private:
        std::atomic<int> count{0};
        std::mutex cout_mutex;
        std::mutex process_logs_lock, yo_kaze_logs_lock;
        std::string process_logs, yo_kaze_logs;
        LogFile * log_file;

        void incrementCount(){
            count++;
        };

        void addToProcessLogs(std::string &addition){
            process_logs_lock.lock();
            process_logs += addition;
            process_logs_lock.unlock();
        }

        void addToYoKazeLogs(std::string &addition){
            yo_kaze_logs_lock.lock();
            yo_kaze_logs += addition;
            yo_kaze_logs_lock.unlock();
        }


        std::mutex exists_mutex;
        std::vector<std::string> names;
        bool is_copy(const std::string &name);
        void make_copy(
            const std::string &src,
            const std::string &des
        );
};

#endif