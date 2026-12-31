#include <iostream>
#include "audioprocessor.h"
#include "threadpool.h"
#include "configfile.h"
#include "text_utils.h"
#include "logfile.h"
#include <algorithm>

using namespace std;
namespace fs = std::filesystem;
const vector<string> VALID = {".mp3", ".opus", ".m4a"};
const fs::path FILE_PATH = fs::absolute(__FILE__);

int main(int argc, char *argv[]){
    ConfigFile configFile;
    if (!configFile.load("configs/releases_config.txt"))
        cout << "Config file didn't load" << endl;

    AudioProcessor p;
    ThreadPool t;
    LogFile logs(FILE_PATH.parent_path() / "logs" / "releases_logs.txt");
    p.addLogFile(&logs);
    string TARGET_DIR=configFile.get("target_dir"),
    ARTIST=configFile.get("artist"),
    GENRE,
    NORMALIZED_DIR,
    RELEASES_DIR=configFile.get("releases_dir");

    bool TITLE_FLAG = configFile.getInt("title_flag");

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
        else if (tag == "-rd" || tag == "--releases_dir"){
            if (i + 1 < argc) {
                RELEASES_DIR = argv[i + 1];
                i++;
            } else {
                cerr << "Error: -rd requires a directory" << endl;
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

    if (TARGET_DIR.empty() || !fs::is_directory(TARGET_DIR))
    {
        cout << "Target directory, {" << TARGET_DIR << "}  doesn't exist." << endl;
        string ASSUME_DIR = RELEASES_DIR + ARTIST;
        if(fs::is_directory(ASSUME_DIR))
        {          
            cout << "Using assumed directory: " << ASSUME_DIR << endl;
            NORMALIZED_DIR = fs::canonical(ASSUME_DIR);
        }
        else
        {
            return 1;
        }
    }
    else {
        NORMALIZED_DIR = fs::canonical(TARGET_DIR);
    }

    string OUTPUT_PATH = NORMALIZED_DIR + "/" + "_output";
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
    
    for (const fs::directory_entry& dir_entry :
        fs::recursive_directory_iterator(NORMALIZED_DIR))
    {
        if (dir_entry.path().string().rfind(OUTPUT_PATH, 0) == 0) 
            continue;
        if (fs::is_directory(dir_entry))
        {
            cout << dir_entry.path().string() << endl;
            std::vector<std::filesystem::directory_entry> entries;
            string album = "";
            std::string title = "";
            int tracknumber = -1;
            fs::path output_folder;

            for(const fs::directory_entry& file_entry :
                fs::recursive_directory_iterator(dir_entry))
            {
                if (std::find(VALID.begin(), VALID.end(), file_entry.path().extension()) != VALID.end()) 
                {
                    entries.push_back(file_entry);
                }
            }
            for (size_t i = 0; i < entries.size(); i++)
            {
                output_folder = fs::path(OUTPUT_PATH) / album;
                std::string basename = entries[i].path().stem();
                title = trim(basename.substr(basename.find("- "), 
                                            basename.length()));
                title = remove_str(title, "- ");
                tracknumber = stoi(trim(basename.substr(0, basename.find(" - "))));
        
                if (ci_find_substr(title, static_cast<string>("instrumental")))
                {
                    album = ARTIST + " Instrumentals";
                    output_folder = fs::path(OUTPUT_PATH) / album;
                }
                else if (entries.size() == 1)
                {
                    album = ARTIST + " Singles";
                    tracknumber = -1;
                    output_folder = fs::path(OUTPUT_PATH) / ("_Singles " + ARTIST);
                }
                else {
                    album = split(dir_entry.path().string(), "/").back();
                    output_folder = fs::path(OUTPUT_PATH) / album;
                }

                
                t.enqueue([&p, path = entries[i].path().string(), tracknumber, album,
                        ARTIST, GENRE, title, TITLE_FLAG, out = output_folder.string()] {
                    p.processFile(
                        path, 
                        tracknumber, 
                        album, 
                        ARTIST, 
                        GENRE, 
                        title, 
                        TITLE_FLAG, 
                        out);
                });
            }
        }
    }
    t.wait();

    logs.addLogs(" - Processed: " + to_string(p.getCount()));
    logs.addLogs(" - Output in: " + OUTPUT_PATH);

    return 0;
}