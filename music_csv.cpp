#include <iostream>
#include "audioprocessor.h"
#include "threadpool.h"
#include "logfile.h"
#include "configfile.h"
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;
const vector<string> VALID = {".mp3", ".opus", ".m4a"};

const fs::path FILE_PATH = fs::absolute(__FILE__);
const fs::path LOGS_PATH = FILE_PATH.parent_path() / "logs" / "music_csv_logs.txt";
const fs::path CSV_PATH = FILE_PATH.parent_path() / "music_data.csv";



int main(int argc, char *argv[])
{
    AudioProcessor p;
    ThreadPool t;
    ConfigFile config;
    LogFile logs(LOGS_PATH);
    LogFile csv(CSV_PATH);
    if(!config.load("configs/music_csv.txt"))
    {
        cout << "Config file didn't load" << endl;
    }

    string TARGET_DIR=config.get("target_dir"),
    NORMALIZED_DIR;

    for (int i = 1; i < argc; i++){
        string tag = argv[i];
        if (tag == "-d" || tag == "--directory"){
            if (i + 1 < argc) {
                TARGET_DIR = argv[i + 1];
                i++;
            } else {
                cerr << "Error: -d requires a directory argument" << endl;
                return 1;
            }
        }
        else if (tag == "-h" || tag == "--help"){
            cout << "Usage: " << argv[0] << " [--directory DIR]" << endl;
            return 0;
        }
    }

    logs.addLogs("target_dir is: " + TARGET_DIR);

    if (TARGET_DIR.empty() || !fs::is_directory(TARGET_DIR)){
        cerr << "Error: Directory " << TARGET_DIR << " does not exist or isn't valid" << endl;
        return 1;
    }
    NORMALIZED_DIR = fs::canonical(TARGET_DIR);

    vector<fs::directory_entry> entries;
    for (auto const& entry : fs::recursive_directory_iterator(NORMALIZED_DIR)) {
        if (find(VALID.begin(), VALID.end(), entry.path().extension()) != VALID.end()) {
            entries.push_back(entry);
        }
    }

    cout << "Found " << entries.size() << " files to process" << endl;
    logs.addLogs("Found " + to_string(entries.size()) + " files to process");
    logs.addLogs("\n" + std::string(50, '-') + "\n");

    string header = "title\talbum\tartist\tgenre\ttrack\trelease\tlocation";

    csv.addLogs(header);
    for (size_t i = 0; i < entries.size(); i++)
    {
        t.enqueue([i, &p, &entries, &csv]{
            p.addCsvLog(
                entries[i].path(),
                &csv
            );
        });
    }

    cout << "Waiting for all tasks to complete..." << endl;
    t.wait();

    cout << " - csv location: " + CSV_PATH.string() << endl;
    logs.addLogs(" - csv location: " + CSV_PATH.string());

    return 0;
}

