#ifndef AUDIOPROCESSOR_H
#define AUDIOPROCESSOR_H

#include <atomic>
#include <mutex>
#include <string>
#include <filesystem>
#include <vector>
#include <atomic>

class AudioProcessor{
    public:
        int getCount(){ return count.load(); }
         void YoKaze(
            std::string file,
            std::string album,
            std::string genre,
            std::string output_folder
        );

        void processFile(
            std::string file,
            std::string album,
            std::string artist,
            std::string genre,
            std::string title,
            bool title_flag,
            std::string output_path
        );
       
        std::string getProcessLogs(){ return process_logs; };
        std::string getYoKazeLogs(){ return yo_kaze_logs; }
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
            std::string file,
            std::string output_dir,
            std::string copy_dir);


    private:
        std::atomic<int> count{0};
        std::mutex cout_mutex;
        std::mutex process_logs_lock, yo_kaze_logs_lock;
        std::string process_logs, yo_kaze_logs;

        void incrementCount(){
            count++;
        };

        void addToProcessLogs(std::string addition){
            process_logs_lock.lock();
            process_logs += addition;
            process_logs_lock.unlock();
        }

        void addToYoKazeLogs(std::string addition){
            yo_kaze_logs_lock.lock();
            yo_kaze_logs += addition;
            yo_kaze_logs_lock.unlock();
        }


        std::mutex exists_mutex;
        std::vector<std::string> names;
        bool is_copy(std::string name);
        void make_copy(std::string src,
                std::string des);
};

#endif