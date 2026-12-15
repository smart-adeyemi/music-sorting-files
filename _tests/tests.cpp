#include <gtest/gtest.h>
#include "audioprocessor.h"
#include "text_utils.h"
#include "file_management.h"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <taglib/fileref.h>

namespace fs = std::filesystem;

// Test trim

TEST(StringUtilsTest, TrimWorks) {
    EXPECT_EQ(trim("  hello  "), "hello");
    EXPECT_EQ(ltrim("  hello"), "hello");
    EXPECT_EQ(rtrim("hello  "), "hello");
}

// Test gbkToUtf8 - "Hello" in GBK is the same as ASCII, directly verify ASCII compatibility
TEST(EncodingTest, GbkToUtf8Basic) {
    EXPECT_EQ(gbkToUtf8("hello"), "hello");
}

// Use the actual GBK bytes of "Chinese characters" to test (need to confirm the exact GBK encoding)
// For example, GBK for "中" is 0xD6 0xD0
TEST(EncodingTest, GbkToUtf8Chinese) {
    std::string gbk_bytes("\xD6\xD0", 2); // GBK for "中"
    std::string utf8 = gbkToUtf8(gbk_bytes);
    // UTF-8 for "中" is 0xE4 0xB8 0xAD
    EXPECT_EQ(utf8, "\xE4\xB8\xAD");
}

TEST(CiFindTest, CifindMismatch) {
    std::string word = "word";
    std::string word2 = "word2";

    EXPECT_EQ(ci_find_substr(word, word2), 0);
}

TEST(CiFindTest, CifindMatch) {
    std::string word = "word";
    std::string word_up = "WORD";
    std::string word_mix = "WoRd";

    EXPECT_EQ(ci_find_substr(word, word_up), 1);
    EXPECT_EQ(ci_find_substr(word_up, word_mix), 1);
    EXPECT_EQ(ci_find_substr(word, word_mix), 1);
}

TEST(Remove, removeStr) {
    std::string str = "some word";
    std::string some = "some";
    std::string word = " word";

    EXPECT_EQ(remove_str(str, some), " word");
    EXPECT_EQ(remove_str(str, word), "some");
}

TEST(Remove, noRemoveStr) {
    std::string str = "some word";
    std::string substr = "apple";

    EXPECT_EQ(remove_str(str, substr), str);
}


// ProcessFile
class AudioProcessorTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create temporary test directory
        tmp_dir = fs::temp_directory_path() / "audio_test";
        fs::create_directories(tmp_dir);
        output_dir = tmp_dir / "output";
        fs::create_directories(output_dir);
    }

    void TearDown() override {
        fs::remove_all(tmp_dir); // Clean up
    }

    fs::path tmp_dir;
    fs::path output_dir;
};


TEST_F(AudioProcessorTest, ProcessFileCopiesAndTags) {
    
    fs::path src_file = tmp_dir / "test.mp3";
    std::ofstream(src_file).put('x');
    
    AudioProcessor p;
    p.processFile(
        src_file.string(),
        -1,
        "Test Album",
        "Test Artist",
        "Test Genre",
        "Test Title",
        true,
        output_dir.string()
    );

    // 3. Verify output file exists and has correct name
    fs::path expected_output = output_dir / "Test Title.mp3";
    EXPECT_TRUE(fs::exists(expected_output));

    // 4. Use TagLib to read the output file and verify tags
    if (fs::exists(expected_output))
    {
        TagLib::FileRef f(expected_output.c_str());
        EXPECT_EQ(f.tag()->title().toCString(), std::string("Test Title"));
        EXPECT_EQ(f.tag()->artist().toCString(), std::string("Test Artist"));
    }
}

// CopyFilter
TEST_F(AudioProcessorTest, CopyFilterHandlesDuplicates) {
    AudioProcessor p;
    fs::path file1 = tmp_dir / "song.mp3";
    fs::path file2 = tmp_dir / "song.opus";
    std::ofstream(file1).put('x');
    std::ofstream(file2).put('x');

    fs::path out = tmp_dir / "out"; fs::create_directories(out);
    fs::path copy = tmp_dir / "copy"; fs::create_directories(copy);

    p.CopyFilter(file1.string(), out.string(), copy.string());
    p.CopyFilter(file2.string(), out.string(), copy.string()); // Same basename

    // First goes to output, second goes to copy
    EXPECT_TRUE(fs::exists(out / "song.mp3"));
    EXPECT_TRUE(fs::exists(copy / "song.opus"));
}

class FilenameTest : public ::testing::Test {
protected:
    fs::path tmp_dir;
    
    void SetUp() override {
        tmp_dir = fs::temp_directory_path() / "filename_test";
        fs::create_directories(tmp_dir);
    }

    void TearDown() override {
        fs::remove_all(tmp_dir);
    }
};

TEST_F(FilenameTest, MakeEdit) {
    std::vector<fs::path> src_files(5, "");
    std::vector<std::string> names(5, "");
    std::vector<std::string> remove = {"random_", "text_"};
    //fs::path src_file = tmp_dir / "radnom_text_1.txt";
    for (int i = 0; i < 5; i++)
    {
        names[i]= "radnom_text_" + std::to_string(i) + ".txt";
        src_files[i] = tmp_dir / names[i];
        std::ofstream(src_files[i]).put('x');
    }
    for (int i = 0; i < 5; i++)
    {
        EXPECT_EQ(cleanName(remove, src_files[i], tmp_dir), true);
    }
    
}