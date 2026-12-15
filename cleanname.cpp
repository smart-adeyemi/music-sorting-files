#include <iostream>
#include <algorithm>
#include <vector>
#include <string>
#include "text_utils.h"
#include "file_management.h"
#include <filesystem>

using namespace std;
namespace fs = std::filesystem;

int main(int argc, char * argv[])
{
    int changed = 0;
    vector<string> remove;
    string TARGET_DIR,
    NORMALIZED_DIR,
    logs;
    for (int i = 1; i < argc; i++)
    {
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
        else if (tag == "-r" || tag == "--remove"){
            if (i + 1 < argc) {
                remove.push_back(argv[i+1]);
                i++;
            } else {
                cerr << "Error: -ar requires an artist name" << endl;
                return 1;
            }
        }
    }

    logs += "target_dir is: " + TARGET_DIR + "\n";

    if (TARGET_DIR.empty() || !fs::is_directory(TARGET_DIR)){
        cout << "Target dir {" << TARGET_DIR << "} doesn't exist";
    }
    else {
        NORMALIZED_DIR = fs::canonical(TARGET_DIR);
    }

    for (const fs::directory_entry& dir_entry :
        fs::recursive_directory_iterator(NORMALIZED_DIR))
    {
        if (fs::is_directory(dir_entry))
        {
            for (const fs::directory_entry& file_entry :
                fs::recursive_directory_iterator(dir_entry))
            {
                if (fs::is_directory(file_entry))
                    continue;
                string filename = file_entry.path().filename();
                string new_name = filename;
                for (int r = 0; r < remove.size(); r++)
                {
                    new_name = remove_str(new_name, remove[r]);
                }
                if (cleanName(remove, file_entry.path(), dir_entry.path()))
                {
                    changed++;
                    logs += "Changed {" + filename + "} to {" + new_name + "}" + "\n";
                }
            }
        }
    }
    
}