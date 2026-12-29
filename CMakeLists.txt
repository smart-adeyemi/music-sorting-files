cmake_minimum_required(VERSION 3.16)
project(edit_music VERSION 1.1 LANGUAGES CXX)

enable_testing()  #Must be in the top-level CMakeLists

find_package(TagLib REQUIRED)

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/headers")

add_library(audio_lib STATIC
    "${LIB_DIR}/audioprocessor.cpp"
    "${LIB_DIR}/threadpool.cpp"
    "${LIB_DIR}/text_utils.cpp"
    "${LIB_DIR}/configfile.cpp"
    "${LIB_DIR}/file_management.cpp"
    "${LIB_DIR}/logfile.cpp"
)
target_include_directories(audio_lib PUBLIC "${LIB_DIR}")
target_link_libraries(audio_lib PUBLIC TagLib::tag)  #Public because tests also need TagLib

add_executable(edit_music edit_music.cpp)
target_link_libraries(edit_music PRIVATE audio_lib)

add_executable(yo_kaze yo_kaze.cpp)
target_link_libraries(yo_kaze PRIVATE audio_lib)

add_executable(releases releases.cpp)
target_link_libraries(releases PRIVATE audio_lib)

add_executable(copy_filter_threads copy_filter_threads.cpp)
target_link_libraries(copy_filter_threads PRIVATE audio_lib)

add_executable(cleanname cleanname.cpp)
target_link_libraries(cleanname PRIVATE audio_lib)

add_executable(music_csv music_csv.cpp)
target_link_libraries(music_csv PRIVATE audio_lib)

add_executable(tests _tests/tests.cpp)
target_link_libraries(tests PRIVATE audio_lib GTest::gtest_main)

#Let CTest automatically discover tests
include(GoogleTest)
gtest_discover_tests(tests)