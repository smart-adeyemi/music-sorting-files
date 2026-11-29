#include <string>
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <vector>

using namespace std;
namespace fs = std::filesystem;
const vector<string> VALID = {".mp3", ".opus", ".m4a"};

void CopyFilter(string file,
                string output_dir,
                string copy_dir);
void make_copy(std::string src,
                std::string des);

int main (int argc, char * argv[])
{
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
        CopyFilter(
            entries[i].path().string(), 
            OUTPUT_DIR,
            COPY_DIR
        );
        cout << i + 1 << " / " << entries.size() << endl;
    };

    string end_logs;
    end_logs += "=== COMPLETED ===\n";
    end_logs += " - Output in: " + OUTPUT_DIR + "\n";

    cout << end_logs << endl;

}


void CopyFilter (string file,
                string output_dir,
                string copy_dir)
{
    const vector<string> VALID = {".mp3", ".opus", ".m4a"};
    std::filesystem::path src_file(file);
    std::string extension = src_file.extension().string();
    std::string basename = src_file.stem().string();
    std::string filename = basename + extension;


    std::string potential_name;
    for (auto ext : VALID)
    {
        potential_name = basename + ext;
        if (std::filesystem::exists(output_dir + "/" + potential_name))
        {
            make_copy(file, copy_dir + "/" + filename);
            return;
        }
    }
    make_copy(file, output_dir + "/" + filename);
};

void make_copy(std::string src,
                std::string des)
{
    try 
    {
     std::filesystem::copy_file(src, des, std::filesystem::copy_options::skip_existing);
    } 
    catch (const std::filesystem::filesystem_error &e) 
    {
        std::cerr << "copy failed: " << e.what() << "\n";
        return;
    }
}