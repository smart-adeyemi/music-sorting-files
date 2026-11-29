#include <iostream>
#include "threadpool.h"
#include "audioprocessor.h"
#include <string>
#include <filesystem>
#include <algorithm>
#include <regex>

//Define
using namespace std;
namespace fs = std::filesystem;
const vector<string> VALID = {".mp3", ".opus", ".m4a"};

int main (int argc, char * argv[])
{
    AudioProcessor p;
    ThreadPool t;
    string logs,
    TARGET_DIR,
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
            logs += "Removing existing output directory: " + OUTPUT_DIR + "\n";
            fs::remove_all(OUTPUT_DIR);
        }
        fs::create_directories(OUTPUT_DIR);
        cout << "Created output directory: " << OUTPUT_DIR << endl;
        logs += "Created output directory: " + OUTPUT_DIR + "\n";

        if (fs::exists(COPY_DIR)) 
        {
            cout << "Removing existing copy directory: " << COPY_DIR << endl;
            logs += "Removing existing copy directory: " + COPY_DIR + "\n";
            fs::remove_all(COPY_DIR);
        }
        fs::create_directories(COPY_DIR);
        cout << "Created copy directory: " << COPY_DIR << endl;
        logs += "Created copy directory: " + COPY_DIR + "\n";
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
    logs += "Found " + to_string(entries.size()) + " files to process" + "\n";

    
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

    /*for (size_t i = 0; i < entries.size(); ++i) {
        p.YoKaze(
            entries[i].path().string(),
            ALBUM,
            GENRE,
            OUTPUT_DIR
        );
    } */

    cout << "Waiting for all tasks to complete..." << endl;
    t.wait();

    string end_logs;
    end_logs += "=== COMPLETED ===\n";
    end_logs += " - Processed: " + to_string(p.getCount()) + " files\n";
    end_logs += " - Output in: " + OUTPUT_DIR + "\n";

    cout << end_logs << endl;
    p.makeLogFile(NORMALIZED_DIR, logs, end_logs);
    p.makeYoKazeLogFile(NORMALIZED_DIR, logs, end_logs);
    return 0;
    

}
