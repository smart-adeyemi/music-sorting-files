#include <iostream>
#include "audioprocessor.h"
#include "threadpool.h"
#include "configfile.h"
#include <algorithm>

using namespace std;
namespace fs = std::filesystem;
const vector<string> VALID = {".mp3", ".opus", ".m4a"};
const string FILE_PATH = fs::absolute(__FILE__).string();

int main(int argc, char *argv[]){
    ConfigFile configFile;
    if (!configFile.load("config.txt"))
        cout << "file didn't load" << endl;

    AudioProcessor p;
    ThreadPool t;
    string logs,
    TARGET_DIR,
    ALBUM,
    ARTIST,
    GENRE,
    NORMALIZED_DIR,
    DEFAULT_DIR=configFile.get("default_dir");

    bool TITLE_FLAG = false;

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

    logs += "target_dir is: " + TARGET_DIR + "\n";

    // Determine target directory
    if (TARGET_DIR.empty() || !fs::is_directory(TARGET_DIR)){
        if (fs::is_directory(DEFAULT_DIR)){
            cout << "Using default directory: " << DEFAULT_DIR << endl;
            logs += "Using default directory: " + DEFAULT_DIR + "\n";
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
    logs += "Using directory: " + NORMALIZED_DIR + "\n";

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
            logs += "Removing existing output directory: " + OUTPUT_PATH + "\n";
            fs::remove_all(OUTPUT_PATH);
        }
        fs::create_directories(OUTPUT_PATH);
        cout << "Created output directory: " << OUTPUT_PATH << endl;
        logs += "Created output directory: " + OUTPUT_PATH + "\n";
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
    logs += "Found " + to_string(entries.size()) + " files to process" + "\n";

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

    string end_logs;
    end_logs += "=== COMPLETED ===\n";
    end_logs += " - Processed: " + to_string(p.getCount()) + " files\n";
    end_logs += " - Output in: " + OUTPUT_PATH + "\n";

    cout << end_logs << endl;
    p.makeLogFile(NORMALIZED_DIR);
    return 0;
}
