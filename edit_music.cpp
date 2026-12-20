#include <iostream>
#include "audioprocessor.h"
#include "threadpool.h"
#include "configfile.h"
#include "logfile.h"
#include <algorithm>

using namespace std;
namespace fs = std::filesystem;
const vector<string> VALID = {".mp3", ".opus", ".m4a"};
const fs::path FILE_PATH = fs::absolute(__FILE__);
const fs::path LOGS_PATH = FILE_PATH.parent_path() / "logs" / "edit_music_logs.txt";

int main(int argc, char *argv[]){
    AudioProcessor p;
    ThreadPool t;
    LogFile logs(LOGS_PATH);
    p.addLogFile(&logs);
    ConfigFile config;
    if (!config.load("configs/edit_music_config.txt"))
    {
        cout << "Config file didn't load" << endl;
        logs.addLogs("config file didn't load\n");
    }

    string TARGET_DIR=config.get("target_dir"),
    ALBUM=config.get("album"),
    ARTIST=config.get("artist"),
    GENRE=config.get("genre"),
    NORMALIZED_DIR,
    DEFAULT_DIR=config.get("default_dir");

    bool TITLE_FLAG = config.getInt("title_flag");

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
        else if (tag == "-al" || tag == "--album"){
            if (i + 1 < argc) {
                ALBUM = argv[i + 1];
                i++;
            } else {
                cerr << "Error: -al requires an album name" << endl;
                return 1;
            }
        }
        else if (tag == "-ar" || tag == "--artist"){
            if (i + 1 < argc) {
                ARTIST = argv[i + 1];
                i++;
            } else {
                cerr << "Error: -ar requires an artist name" << endl;
                return 1;
            }
        }
        else if (tag == "-g" || tag == "--genre"){
            if (i + 1 < argc) {
                GENRE = argv[i + 1];
                i++;
            } else {
                cerr << "Error: -g requires an genre" << endl;
                return 1;
            }
        }
        else if (tag == "-t" || tag == "--title"){
            TITLE_FLAG = true;
        }
        else if (tag == "-h" || tag == "--help"){
            cout << "Usage: " << argv[0] << " [--directory DIR] [--album NAME] [--artist NAME] " << endl;
            cout << "[--title] Makes title tag equal the filename" << endl;
            cout << "[--format] is used to decide what audio formaat to use. type 'all' to avoid conversion" << endl;
            return 0;
        }
        else{
            cout << "Unknown option: " << argv[i] << endl;
            return 1;
        }
    }

    logs.addLogs("target_dir is: " + TARGET_DIR);

    // Determine target directory
    if (TARGET_DIR.empty() || !fs::is_directory(TARGET_DIR)){
        if (fs::is_directory(DEFAULT_DIR)){
            cout << "Using default directory: " << DEFAULT_DIR << endl;
            logs.addLogs("Using default directory: " + DEFAULT_DIR);
            ALBUM = "_Singletons";
            NORMALIZED_DIR = fs::canonical(DEFAULT_DIR);
        }
        else{
            cerr << "Error: Directory " << TARGET_DIR << " does not exist and default directory " 
                 << DEFAULT_DIR << " is also inaccessible" << endl;
            return 1;
        }
    }
    else {
        NORMALIZED_DIR = fs::canonical(TARGET_DIR);
    }

    if (NORMALIZED_DIR == DEFAULT_DIR && ALBUM.empty())
        ALBUM = "_Singletons";

    cout << "Using directory: " << NORMALIZED_DIR << endl;
    logs.addLogs("Using directory: " + NORMALIZED_DIR);

    fs::current_path(NORMALIZED_DIR);

    string OUTPUT_PATH;
    if (!ALBUM.empty()) {
        OUTPUT_PATH = NORMALIZED_DIR + "/" + ALBUM + "/";
    } else {
        OUTPUT_PATH = NORMALIZED_DIR + "/_output/";
    }
    
    try {
        if (fs::exists(OUTPUT_PATH)) {
            cout << "Removing existing output directory: " << OUTPUT_PATH << endl;
            logs.addLogs("Removing existing output directory: " + OUTPUT_PATH);
            fs::remove_all(OUTPUT_PATH);
        }
        fs::create_directories(OUTPUT_PATH);
        cout << "Created output directory: " << OUTPUT_PATH << endl;
        logs.addLogs("Created output directory: " + OUTPUT_PATH);
    } catch (const fs::filesystem_error& e) {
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
    logs.addLogs("\n" + std::string(50, '-') + "\n");

    for (size_t i = 0; i < entries.size(); ++i) {
        string output_folder = ALBUM.empty() ? "_output" : ALBUM;
        t.enqueue([i, &p, &entries, &ALBUM, &ARTIST, &GENRE, &TITLE_FLAG, output_folder] {
            p.processFile(
                entries[i].path().string(),
                -1,
                ALBUM, 
                ARTIST, 
                GENRE,
                "",
                TITLE_FLAG, 
                output_folder
            );
        });
    }

    cout << "Waiting for all tasks to complete..." << endl;
    t.wait();

    cout << " - Processed: " + to_string(p.getCount()) << endl;
    cout << " - Output in: " + OUTPUT_PATH << endl;

    logs.addLogs(" - Processed: " + to_string(p.getCount()));
    logs.addLogs(" - Output in: " + OUTPUT_PATH);

    return 0;
}
