cmake_minimum_required(VERSION 3.20)
project(vectordb CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(vectordb src/index/flat_index.cpp)
target_include_directories(vectordb PUBLIC include)

include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.15.2)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(tests tests/test_flat_index.cpp)
target_link_libraries(tests PRIVATE vectordb GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(tests)
add_executable(demo demo.cpp)
target_link_libraries(demo PRIVATE vectordb)
add_executable(hnsw_tests tests/test_hnsw.cpp)
target_link_libraries(hnsw_tests PRIVATE vectordb GTest::gtest_main)
gtest_discover_tests(hnsw_tests)
add_executable(db_tests tests/test_vector_db.cpp)
target_link_libraries(db_tests PRIVATE vectordb GTest::gtest_main)
gtest_discover_tests(db_tests)
