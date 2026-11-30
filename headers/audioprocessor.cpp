#include "audioprocessor.h"
#include <iostream>
#include <taglib/fileref.h>
#include <taglib/mpegfile.h>
#include <taglib/attachedpictureframe.h>

#include <taglib/id3v2tag.h>
#include <taglib/id3v2frame.h>
#include <taglib/textidentificationframe.h>   

#include <taglib/mp4file.h>
#include <taglib/mp4tag.h>
#include <taglib/mp4coverart.h>
#include <taglib/mp4item.h>

#include <taglib/flacfile.h>

#include <taglib/tfilestream.h>

#include <string>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <regex>

#include <fstream>
#include <iconv.h>      
#include <cerrno>       
#include <cstring>      
#include <vector>        
#include "text_utils.h"

bool AudioProcessor::is_copy(std::string name)
    {
        bool exists;
        exists_mutex.lock();
        if (std::find(names.begin(), names.end(), name) != names.end()){
            exists = true;
            names.push_back(name);
        }
        else{
            exists = false;
            names.push_back(name);
        }
        exists_mutex.unlock();
        return exists;
    }

void AudioProcessor::make_copy(
    std::string src,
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

void AudioProcessor::CopyFilter (
        std::string file,
        std::string output_dir,
        std::string copy_dir)
{
    std::filesystem::path src_file(file);
    std::string extension = src_file.extension().string();
    std::string basename = src_file.stem().string();
    std::string filename = src_file.filename().string();

    if (is_copy(basename))
    {
        make_copy(file, copy_dir + "/" + filename);
        std::cout << "Found copy of " << basename << std::endl;
        return;
    }

    make_copy(file, output_dir + "/" + filename);
    std::cout << "Adding " << basename << std::endl;
    return;

};


void AudioProcessor::YoKaze(
            std::string file,
            std::string album,
            std::string genre,
            std::string output_path)
{
    std::filesystem::path src_file(file);
    std::string extension = src_file.extension().string();
    std::string basename = src_file.stem().string();
    std::string logs,
    artist,
    title = basename,
    output_folder,
    copy_dir = src_file.parent_path().string() + "/_copies";
    bool copy;

    logs += file + "\n\n";

    std::regex hyphon{R"(-+)"};
    std::regex artcore{R"(^Artcore ｜ )"}; 
    std::regex official{R"(^\[Official\] )"};

    if (std::regex_search(title, official))
    {
        title = trim( std::regex_replace(title, official, "") );
    }
    if (std::regex_search(title, artcore))
    {
        title = trim(std::regex_replace(title, artcore, ""));
    }
    if (std::regex_search(title, hyphon))
    {
        artist = trim(title.substr(0, title.find('-')));
        title  = trim(title.substr(title.find('-') + 1));
    }

    std::string destination = output_path + "/" + title + extension;
    
    if (!std::filesystem::exists(destination))
    {
        output_folder = output_path;
        copy = false;
    }
    else
    {
        output_folder = copy_dir; 
        copy = true;
    }

    std::string is_copy = copy ? "True\n" : "False\n";
    logs += "Title: " + title + "\n";
    logs += "Artist: " + artist + "\n";
    logs += "Copy: " + is_copy;
    logs += "Location: " + output_folder + "\n";
    logs += "\n" + std::string(50, '-') + "\n\n";

    addToYoKazeLogs(logs);

    processFile(
        file,
        album,
        artist,
        genre,
        title,
        true,
        output_folder
    );
    
}

void AudioProcessor::makeLogFile(
        std::string dir_location,
        std::string start,
        std::string end
)
{
    std::string log_file,
    dir_path;
    log_file = dir_location + "/_edit_music_logs.txt";
    //fs::remove(log_file);
    std::ofstream LogFile(log_file);

    LogFile << "Logs destination: " << log_file << std::endl;
    LogFile << "Dir_path: " << dir_path << "\n\n";
    if (!start.empty()){LogFile << start << "\n\n";}
    LogFile << process_logs << std::endl;
    LogFile << "\nTotal files: " << getCount() << "\n";
    if (!end.empty()){LogFile << "" << end;}

    LogFile.close();
}

void AudioProcessor::makeYoKazeLogFile(
        std::string dir_location,
        std::string start,
        std::string end
)
{
    std::string log_file,
    dir_path;
    log_file = dir_location + "/_yo_kaze_logs.txt";
    //fs::remove(log_file);
    std::ofstream LogFile(log_file);

    LogFile << "Logs destination: " << log_file << std::endl;
    LogFile << "Dir_path: " << dir_path << "\n\n";
    if (!start.empty()){LogFile << start << "\n\n";}
    LogFile << yo_kaze_logs << std::endl;
    LogFile << "\nTotal files: " << getCount() << "\n";
    if (!end.empty()){LogFile << "" << end;}

    LogFile.close();
}

std::string setTags(
    auto * tag,
    std::string basename,
    std::string title,
    std::string og_title,
    std::string album,
    std::string og_album,
    std::string artist,
    std::string og_artist,
    std::string genre,
    std::string og_genre,
    bool title_flag
    )
{
    std::string logs;
    if (!album.empty())
    {
        tag->setAlbum(TagLib::String(album, TagLib::String::UTF8));
        logs += "set album: " + album + "\n";
    }
    else
    {
        tag->setAlbum(TagLib::String(og_album, TagLib::String::UTF8));
        logs += "stuck with album: " + og_album + "\n";
    }

    if (!artist.empty())
    {
        tag->setArtist(TagLib::String(artist, TagLib::String::UTF8));
        logs += "set artist: " + artist + "\n";
    }
    else
    {
        tag->setArtist(TagLib::String(og_artist, TagLib::String::UTF8));
        logs += "stuck with artist: " + og_artist + "\n";
    }

    if (!genre.empty())
    {
        tag->setGenre(TagLib::String(genre, TagLib::String::UTF8));
        logs += "set genre: " + genre + "\n";
    }
    else
    {
        tag->setGenre(TagLib::String(og_genre, TagLib::String::UTF8));
        logs += "stuck with genre: " + og_genre + "\n";
    }
    
    if (!title.empty())
    {
        tag->setTitle(TagLib::String(title, TagLib::String::UTF8));
        logs += "set title: " + title + "\n";
    }
    else if (title_flag)
    {
        tag->setTitle(TagLib::String(basename, TagLib::String::UTF8));
        logs += "set title: " + basename + "\n";
    }
    else
    {
        tag->setTitle(TagLib::String(og_title, TagLib::String::UTF8));
        logs += "stuck with title: " + og_title + "\n";
    }

    return logs;
};

void AudioProcessor::processFile(
        std::string file,
        std::string album,
        std::string artist,
        std::string genre,
        std::string title,
        bool title_flag,
        std::string output_folder
    )
{
    std::string logs;
    std::string cover = ""; 
    std::string image_type;
    std::filesystem::path src_file(file);
    std::string extension = src_file.extension().string();
    std::string basename = src_file.stem().string();

    logs += file + "\n\n";

    std::string og_album, og_artist, og_genre, og_title;

    std::string src_dir = src_file.parent_path().string() + "/";
    

    std::filesystem::create_directories(output_folder);
    std::filesystem::path copyPath = std::filesystem::path(output_folder) / (basename + extension);
    if (!title.empty())
    {
        copyPath = std::filesystem::path(output_folder) / (title + extension);
    }

    std::string copy = copyPath.string();

    make_copy(file, copyPath);

    TagLib::FileRef f(copy.c_str());

    std::filesystem::path coverPath;
    for (std::string ext : {".jpg", ".jpeg", ".png"}) {
        auto candidate = src_dir + (basename + ext);
        if (std::filesystem::exists(candidate)) {
            coverPath = candidate;
            cover = coverPath.string();
            image_type = ext.substr(1);
            break;
        }
    }

    TagLib::ByteVector imageData;
    if (coverPath.empty())
    {
        std::cout << "No image found for: " << src_dir + basename + ".ext" << std::endl;
    }
    else
    {
        TagLib::FileStream img(cover.c_str(), true);
        if (!img.isOpen()) {
            std::cerr << "could not open cover image: " << cover << std::endl;
            return;
        }
        imageData = img.readBlock(img.length());
    }


    if (extension == ".mp3")
    {
        TagLib::ID3v2::FrameFactory::instance()->setDefaultTextEncoding(TagLib::String::UTF8);
        TagLib::MPEG::File f(copy.c_str());
        TagLib::ID3v2::Tag *tag = f.ID3v2Tag(false);
        if (!tag) {
            tag = f.ID3v2Tag(true);
        }

        // Read original tags from the ORIGINAL file (was incorrectly using f)
        TagLib::MPEG::File ogf(file.c_str());
        TagLib::ID3v2::Tag *og_tag = ogf.ID3v2Tag(false);
        if (!og_tag) {
            og_tag = ogf.ID3v2Tag(true);
        }

        // Helper: extract raw ID3v2 frame bytes and transcode GBK -> UTF-8 if needed.
        auto getRawTagString = [](TagLib::ID3v2::Tag* t, const char* frameId) -> std::string {
            /*frameListMap() is a std::map<std::string, FrameList>. 
            TIT2 = title, 
            TALB = album, 
            TPE1 = artist, 
            TCON = genre
            */
            auto frames = t->frameListMap()[frameId];
            if (frames.isEmpty()) return "";

            auto* textFrame = dynamic_cast<TagLib::ID3v2::TextIdentificationFrame*>(frames.front());
            if (!textFrame) return "";

            // render() returns the complete frame (header + data), need to skip the header
            TagLib::ByteVector fullFrame = textFrame->render();
            
            // ID3v2.3/2.4 frame header is 10 bytes (2.2 is 6 bytes, but TIT2 is usually 4 characters in 2.3+)
            // More reliably: use textFrame->toString()? No, that's already decoded.
            // Actually the safest approach is to use the frame's fieldData via a subclass,
            // but since we can't, let's extract from render().
            
            // ID3v2.3+ header: 4 bytes ID + 4 bytes size + 2 bytes flags = 10 bytes
            // ID3v2.2 header: 3 bytes ID + 3 bytes size = 6 bytes
            // TIT2 frame ID is 4 chars, so it's v2.3+
            size_t headerSize = 10;
            if (fullFrame.size() <= headerSize) return "";
            
            TagLib::ByteVector raw = fullFrame.mid(headerSize); //skipping the header to get raw
            
            // Skip the encoding byte (first byte of field data)
            /*
            0 = ISO-8859-1 (Latin-1) — this is what our GBK file lies about
            1 = UTF-16 with BOM
            2 = UTF-16BE (v2.4 only)
            3 = UTF-8 (v2.4 only)
            */
            if (raw.size() > 1 && (raw[0] == 0 || raw[0] == 1 || raw[0] == 2 || raw[0] == 3)) {
                raw = raw.mid(1);
            }



            std::string bytes(raw.data(), raw.size()); //Convert bytevector to string

            // GBK detection heuristic
            //Heuristic. GBK lead bytes are in 0x81–0xFE. ASCII is 0x00–0x7F
            bool likelyGbk = false;
            for (size_t i = 0; i < bytes.size(); ++i) {
                unsigned char c = bytes[i];
                if (c >= 0x81 && c <= 0xFE) {
                    likelyGbk = true;
                    break;
                }
            }

            if (likelyGbk) {
                return gbkToUtf8(bytes);
            }
            return bytes;
        };

        /*
        TIT2 = title, 
        TALB = album, 
        TPE1 = artist, 
        TCON = genre
        */

        og_title  = getRawTagString(og_tag, "TIT2");
        og_album  = getRawTagString(og_tag, "TALB");
        og_artist = getRawTagString(og_tag, "TPE1");
        og_genre  = getRawTagString(og_tag, "TCON");

        logs += "og_album: " + og_album + "\n";
        logs += "og_artist: " + og_artist + "\n";
        logs += "og_genre: " + og_genre + "\n";
        logs += "og_title: " + og_title + "\n";

        logs += "\n";

        if (cover.length())
        {
            std::vector<TagLib::ID3v2::Frame*> toRemove;
            for (auto *frame : tag->frameListMap()["APIC"]) {
                toRemove.push_back(frame);
            }
            for (auto *frame : toRemove) {
                tag->removeFrame(frame);
            }

            auto * frame = new TagLib::ID3v2::AttachedPictureFrame;

            if (image_type == "jpg" || image_type == "jpeg")
                frame->setMimeType("image/jpeg");
            else if (image_type == "png")
                frame->setMimeType("image/png");

            frame->setType(TagLib::ID3v2::AttachedPictureFrame::FrontCover);
            frame->setPicture(imageData);
            tag->addFrame(frame);
            //f.save();
        }

        logs += setTags(
            tag,
            basename,
            title,
            og_title,
            album,
            og_album,
            artist,
            og_artist,
            genre,
            og_genre,
            title_flag
        );
        f.save();
        /*
        if (!album.empty())
        {
            tag->setAlbum(TagLib::String(album, TagLib::String::UTF8));
            logs += "set album: " + album + "\n";
        }
        else
        {
            tag->setAlbum(TagLib::String(og_album, TagLib::String::UTF8));
            logs += "stuck with album: " + og_album + "\n";
        }

        if (!artist.empty())
        {
            tag->setArtist(TagLib::String(artist, TagLib::String::UTF8));
            logs += "set artist: " + artist + "\n";
        }
        else
        {
            tag->setArtist(TagLib::String(og_artist, TagLib::String::UTF8));
            logs += "stuck with artist: " + og_artist + "\n";
        }

        if (!genre.empty())
        {
            tag->setGenre(TagLib::String(genre, TagLib::String::UTF8));
            logs += "set genre: " + genre + "\n";
        }
        else
        {
            tag->setGenre(TagLib::String(og_genre, TagLib::String::UTF8));
            logs += "stuck with genre: " + og_genre + "\n";
        }
        
        if (!title.empty())
        {
            tag->setTitle(TagLib::String(title, TagLib::String::UTF8));
            logs += "set title: " + title + "\n";
        }
        else if (title_flag)
        {
            tag->setTitle(TagLib::String(basename, TagLib::String::UTF8));
            logs += "set title: " + basename + "\n";
        }
        else
        {
            tag->setTitle(TagLib::String(og_title, TagLib::String::UTF8));
            logs += "stuck with title: " + og_title + "\n";
        }

        f.save();
        */
    }
    else if (extension == ".flac")
    {
        TagLib::FLAC::File f(copy.c_str());
        if (!f.isValid()) { std::cerr << "invalid flac\n"; return; }

        if (cover.length())
        {
            f.removePictures();
            auto *picture = new TagLib::FLAC::Picture;
            picture->setData(imageData);

            if (image_type == "jpg" || image_type == "jpeg")
                picture->setMimeType("image/jpeg");
            else if (image_type == "png")
                picture->setMimeType("image/png"); 

            picture->setType(TagLib::FLAC::Picture::FrontCover);
            f.addPicture(picture);
            //f.save();
        }

        TagLib::FLAC::File ogf(file.c_str());
        auto *og_tag = ogf.tag();
        og_title = og_tag->title().toCString(true);
        og_album = og_tag->album().toCString(true);
        og_artist = og_tag->artist().toCString(true);
        og_genre = og_tag->genre().toCString(true);

        logs += "og_album: " + og_album + "\n";
        logs += "og_artist: " + og_artist + "\n";
        logs += "og_genre: " + og_genre + "\n";
        logs += "og_title: " + og_title + "\n";

        logs += "\n";

        auto *tag = f.tag();

        logs += setTags(
            tag,
            basename,
            title,
            og_title,
            album,
            og_album,
            artist,
            og_artist,
            genre,
            og_genre,
            title_flag
        );
        f.save();
        /*
        if (!album.empty())
        {
            tag->setAlbum(TagLib::String(album, TagLib::String::UTF8));
            logs += "set album: " + album + "\n";
        }
        else
        {
            tag->setAlbum(TagLib::String(og_album, TagLib::String::UTF8));
            logs += "stuck with album: " + og_album + "\n";
        }

        if (!artist.empty())
        {
            tag->setArtist(TagLib::String(artist, TagLib::String::UTF8));
            logs += "set artist: " + artist + "\n";
        }
        else
        {
            tag->setArtist(TagLib::String(og_artist, TagLib::String::UTF8));
            logs += "stuck with artist: " + og_artist + "\n";
        }

        if (!genre.empty())
        {
            tag->setGenre(TagLib::String(genre, TagLib::String::UTF8));
            logs += "set genre: " + genre + "\n";
        }
        else
        {
            tag->setGenre(TagLib::String(og_genre, TagLib::String::UTF8));
            logs += "stuck with genre: " + og_genre + "\n";
        }
        
        if (!title.empty())
        {
            tag->setTitle(TagLib::String(title, TagLib::String::UTF8));
            logs += "set title: " + title + "\n";
        }
        else if (title_flag)
        {
            tag->setTitle(TagLib::String(basename, TagLib::String::UTF8));
            logs += "set title: " + basename + "\n";
        }
        else
        {
            tag->setTitle(TagLib::String(og_title, TagLib::String::UTF8));
            logs += "stuck with title: " + og_title + "\n";
        }

        f.save();
        */
    }
    else if (extension == ".m4a")
    {
        TagLib::MP4::File f(copy.c_str());
        if (!f.isValid()) { std::cerr << "invalid m4a\n"; return; }
        auto *tag = f.tag();

        if (cover.length())
        {   
            TagLib::MP4::CoverArt coverArt(TagLib::MP4::CoverArt::JPEG, imageData);
            TagLib::MP4::CoverArtList coverArtList;
            coverArtList.append(coverArt);
            tag->setItem("covr", TagLib::MP4::Item(coverArtList));
            //f.save();
        }

        TagLib::MP4::File ogf(file.c_str());
        auto *og_tag = ogf.tag();
        og_title = og_tag->title().toCString(true);
        og_album = og_tag->album().toCString(true);
        og_artist = og_tag->artist().toCString(true);
        og_genre = og_tag->genre().toCString(true);

        logs += "og_album: " + og_album + "\n";
        logs += "og_artist: " + og_artist + "\n";
        logs += "og_genre: " + og_genre + "\n";
        logs += "og_title: " + og_title + "\n";

        logs += "\n";

        logs += setTags(
            tag,
            basename,
            title,
            og_title,
            album,
            og_album,
            artist,
            og_artist,
            genre,
            og_genre,
            title_flag
        );
        f.save();
        /*
        if (!album.empty())
        {
            tag->setAlbum(TagLib::String(album, TagLib::String::UTF8));
            logs += "set album: " + album + "\n";
        }
        else
        {
            tag->setAlbum(TagLib::String(og_album, TagLib::String::UTF8));
            logs += "stuck with album: " + og_album + "\n";
        }

        if (!artist.empty())
        {
            tag->setArtist(TagLib::String(artist, TagLib::String::UTF8));
            logs += "set artist: " + artist + "\n";
        }
        else
        {
            tag->setArtist(TagLib::String(og_artist, TagLib::String::UTF8));
            logs += "stuck with artist: " + og_artist + "\n";
        }

        if (!genre.empty())
        {
            tag->setGenre(TagLib::String(genre, TagLib::String::UTF8));
            logs += "set genre: " + genre + "\n";
        }
        else
        {
            tag->setGenre(TagLib::String(og_genre, TagLib::String::UTF8));
            logs += "stuck with genre: " + og_genre + "\n";
        }
        
        if (!title.empty())
        {
            tag->setTitle(TagLib::String(title, TagLib::String::UTF8));
            logs += "set title: " + title + "\n";
        }
        else if (title_flag)
        {
            tag->setTitle(TagLib::String(basename, TagLib::String::UTF8));
            logs += "set title: " + basename + "\n";
        }
        else
        {
            tag->setTitle(TagLib::String(og_title, TagLib::String::UTF8));
            logs += "stuck with title: " + og_title + "\n";
        }

        f.save();
        */
    }
    logs += "\n" + std::string(50, '-') + "\n\n";
    addToProcessLogs(logs);
    incrementCount();
    //std::cout << "processed " + file + " see " + copy << std::endl;
    return;
};

