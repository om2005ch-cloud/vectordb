#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "vector_db.hpp"

// a fresh log file for each test
static std::string freshLog(const std::string& name) {
    auto path = std::filesystem::temp_directory_path() / (name + ".wal");
    std::filesystem::remove(path);
    return path.string();
}

TEST(VectorDB, DataSurvivesRestart) {
    auto path = freshLog("restart");
    {
        VectorDB db(path, 2);
        db.add({1, 0});
        db.add({0, 1});
        EXPECT_TRUE(db.remove(0));
    }
    VectorDB db(path, 2);
    auto r = db.search({1, 0}, 5);
    ASSERT_EQ(r.size(), 1u);
    EXPECT_EQ(r[0].second, 1);
}

TEST(VectorDB, IgnoresHalfWrittenRecord) {
    auto path = freshLog("crash");
    {
        VectorDB db(path, 2);
        db.add({1, 0});
    }
    std::ofstream(path, std::ios::app | std::ios::binary) << "Axx";  // fake crash
    {
        VectorDB db(path, 2);
        EXPECT_EQ(db.search({1, 0}, 5).size(), 1u);
        db.add({0, 1});
    }
    VectorDB db(path, 2);
    EXPECT_EQ(db.search({1, 0}, 5).size(), 2u);
}

TEST(VectorDB, RejectsWrongDimension) {
    auto path = freshLog("dim");
    { VectorDB db(path, 2); }
    EXPECT_THROW(VectorDB(path, 3), std::runtime_error);
}
TEST(VectorDB, TextSurvivesRestart) {
    auto path = freshLog("text");
    {
        VectorDB db(path, 2);
        db.add({1, 0}, "Swiggy food order");
    }  // database closes here
    VectorDB db(path, 2);  // and opens again
    EXPECT_EQ(db.text(0), "Swiggy food order");
}
TEST(VectorDB, RestartsFromSnapshotAndNewerLog) {
    auto path = freshLog("snap");
    {
        VectorDB db(path, 2);
        db.add({1, 0}, "first");
        db.checkpoint();
        db.add({0, 1}, "second");  // only in the log
        db.remove(0);
    }
    VectorDB db(path, 2);
    ASSERT_EQ(db.size(), 2);
    EXPECT_EQ(db.text(1), "second");
    EXPECT_FALSE(db.contains(0));
    EXPECT_TRUE(db.contains(1));
}