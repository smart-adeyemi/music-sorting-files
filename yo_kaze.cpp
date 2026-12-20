#include <iostream>
#include "threadpool.h"
#include "audioprocessor.h"
#include "logfile.h"
#include "configfile.h"
#include <string>
#include <filesystem>
#include <algorithm>
#include <regex>

//Define
using namespace std;
namespace fs = std::filesystem;
const vector<string> VALID = {".mp3", ".opus", ".m4a"};
const fs::path FILE_PATH = fs::absolute(__FILE__);

int main (int argc, char * argv[])
{
    AudioProcessor p;
    ThreadPool t;
    LogFile logs(FILE_PATH.parent_path() / "logs" / "yo_kaze_logs.txt");
    p.addLogFile(&logs);
    ConfigFile config;
    if (!config.load("configs/yo_kaze_config.txt"));
    {
        cout << "Config file didn't load" << endl;
        logs.addLogs("config file didn't load\n");
    }
    string TARGET_DIR,
    COPY_DIR,
    OUTPUT_DIR,
    ALBUM="Yo Kaze",
    GENRE="Artcore",
    NORMALIZED_DIR;

    string tag;
    for (int i = 0; i < argc; i++)
    {
        tag = argv[i];
        if (tag == "-d" || tag == "--directory")
        {
            TARGET_DIR = argv[i + 1];
            i++;
        }
        else if (tag == "-h" || tag == "-help")
        {
            cout << "Options: " << endl;
            cout << "-d, --directory    Directory with Yo Kaze files";
            cout << "-h, --help         Shows help message" << endl;
            return 0;
        }
    }

    if (TARGET_DIR.length() == 0)
    {
        cout << "No target dir" << endl;
        return 1;
    }

    if (!fs::exists(TARGET_DIR))
    {
        cout << "Target dir " << TARGET_DIR << " doesn't exist" << endl;
        return 1;
    }
    else
    {
        NORMALIZED_DIR = fs::canonical(TARGET_DIR);
        OUTPUT_DIR = NORMALIZED_DIR + "/_output";
        COPY_DIR = NORMALIZED_DIR + "/_copies";
    }

    fs::current_path(NORMALIZED_DIR);

    try {
        if (fs::exists(OUTPUT_DIR)) 
        {
            cout << "Removing existing output directory: " << OUTPUT_DIR << endl;
            logs.addLogs("Removing existing output directory: " + OUTPUT_DIR);
            fs::remove_all(OUTPUT_DIR);
        }
        fs::create_directories(OUTPUT_DIR);
        cout << "Created output directory: " << OUTPUT_DIR << endl;
        logs.addLogs("Created output directory: " + OUTPUT_DIR);

        if (fs::exists(COPY_DIR)) 
        {
            cout << "Removing existing copy directory: " << COPY_DIR << endl;
            logs.addLogs("Removing existing copy directory: " + COPY_DIR);
            fs::remove_all(COPY_DIR);
        }
        fs::create_directories(COPY_DIR);
        cout << "Created copy directory: " << COPY_DIR << endl;
        logs.addLogs("Created copy directory: " + COPY_DIR);
    } 
    catch (const fs::filesystem_error& e) 
    {
        cerr << "Filesystem error: " << e.what() << endl;
        return 1;
    }

    vector<fs::directory_entry> entries;
    for (auto const& entry : fs::directory_iterator(NORMALIZED_DIR)) {
        if (find(VALID.begin(), VALID.end(), entry.path().extension()) != VALID.end()) {
            entries.push_back(entry);
        }
    }

    cout << "Found " << entries.size() << " files to process" << endl;
    logs.addLogs("Found " + to_string(entries.size()) + " files to process");

    
    for (size_t i = 0; i < entries.size(); ++i) {
        t.enqueue([i, &p, &entries, &ALBUM, &GENRE, &OUTPUT_DIR] {
            p.YoKaze(
                entries[i].path().string(), 
                ALBUM, 
                GENRE,
                OUTPUT_DIR
            );
        });
    } 

    cout << "Waiting for all tasks to complete..." << endl;
    t.wait();


    logs.addLogs(" - Processed: " + to_string(p.getCount()));
    logs.addLogs(" - Output in: " + OUTPUT_DIR);

    //p.makeLogFile(NORMALIZED_DIR, logs, end_logs);
    //p.makeYoKazeLogFile(NORMALIZED_DIR, logs, end_logs);
    return 0;
    

}
