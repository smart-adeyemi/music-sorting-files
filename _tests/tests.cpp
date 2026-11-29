#include <gtest/gtest.h>
#include "audioprocessor.h"
#include "text_utils.h"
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
    // 1. Create a minimal valid mp3 file (or use an existing small sample file)
    // Simplest approach: copy a small mp3 file from test resources
    fs::path src_file = tmp_dir / "test.mp3";
    // ... (actual project may need a test_data/test.mp3 with minimal valid ID3 header)
    
    // If you don't have a real mp3, you can at least test copy behavior (processFile will fail when TagLib opens the file,
    // but copy already completed - you can verify copy logic separately, or make processFile return a status)
    
    AudioProcessor p;
    p.processFile(
        src_file.string(),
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
    TagLib::FileRef f(expected_output.c_str());
    EXPECT_EQ(f.tag()->title().toCString(), std::string("Test Title"));
    EXPECT_EQ(f.tag()->artist().toCString(), std::string("Test Artist"));
}

// CopyFilter
TEST_F(AudioProcessorTest, CopyFilterHandlesDuplicates) {
    AudioProcessor p;
    fs::path file1 = tmp_dir / "song.mp3";
    fs::path file2 = tmp_dir / "song_copy.mp3"; // Same basename, different filename
    std::ofstream(file1).put('x');
    std::ofstream(file2).put('x');

    fs::path out = tmp_dir / "out"; fs::create_directories(out);
    fs::path copy = tmp_dir / "copy"; fs::create_directories(copy);

    p.CopyFilter(file1.string(), out.string(), copy.string());
    p.CopyFilter(file2.string(), out.string(), copy.string()); // Same basename

    // First goes to output, second goes to copy
    EXPECT_TRUE(fs::exists(out / "song.mp3"));
    EXPECT_TRUE(fs::exists(copy / "song_copy.mp3"));
}