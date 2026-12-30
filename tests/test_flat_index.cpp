#include <gtest/gtest.h>

#include <stdexcept>

#include "flat_index.hpp"

TEST(FlatIndex, ReturnsClosestFirst) {
    FlatIndex index(2);
    index.add(1, {1, 0});
    index.add(2, {0, 1});
    index.add(3, {1, 1});
    auto r = index.search({1, 0}, 2);
    ASSERT_EQ(r.size(), 2u);
    EXPECT_EQ(r[0].id, 1u);
    EXPECT_EQ(r[1].id, 3u);
    EXPECT_NEAR(r[0].score, 1.0f, 1e-6f);
}

TEST(FlatIndex, AddAndRemove) {
    FlatIndex index(2);
    EXPECT_TRUE(index.add(1, {1, 0}));
    EXPECT_FALSE(index.add(1, {0, 1}));
    EXPECT_TRUE(index.remove(1));
    EXPECT_FALSE(index.remove(1));
    EXPECT_TRUE(index.search({1, 0}, 5).empty());
}

TEST(FlatIndex, RejectsBadInput) {
    FlatIndex index(2);
    EXPECT_THROW(index.add(1, {1, 2, 3}), std::invalid_argument);
    EXPECT_THROW(index.add(1, {0, 0}), std::invalid_argument);
}
