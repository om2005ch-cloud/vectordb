#include <gtest/gtest.h>

#include <random>
#include <stdexcept>
#include <vector>

#include "flat_index.hpp"
#include "hnsw_index.hpp"

TEST(HNSW, EmptyIndexReturnsNothing) {
    HNSWIndex index;
    EXPECT_TRUE(index.search({1, 0}, 3, 10).empty());
}

TEST(HNSW, ReturnsClosestFirst) {
    HNSWIndex index;
    index.add({1, 0});
    index.add({0, 1});
    index.add({1, 1});
    auto r = index.search({1, 0}, 2, 10);
    ASSERT_EQ(r.size(), 2u);
    EXPECT_EQ(r[0].second, 0);
    EXPECT_EQ(r[1].second, 2);
}

TEST(HNSW, RejectsBadInput) {
    HNSWIndex index;
    EXPECT_THROW(index.add({0, 0}), std::invalid_argument);
    index.add({1, 0});
    EXPECT_THROW(index.add({1, 2, 3}), std::invalid_argument);
    EXPECT_THROW(index.search({1}, 1, 10), std::invalid_argument);
}

TEST(HNSW, RecallStaysHigh) {
    std::mt19937 rng(42);
    std::normal_distribution<float> dist;
    auto randomVec = [&] {
        std::vector<float> v(16);
        for (float& x : v) x = dist(rng);
        return v;
    };
    FlatIndex flat(16);
    HNSWIndex hnsw;
    for (int i = 0; i < 2000; i++) {
        auto v = randomVec();
        flat.add(i, v);
        hnsw.add(v);
    }
    int correct = 0;
    for (int i = 0; i < 50; i++) {
        auto q = randomVec();
        auto truth = flat.search(q, 10);
        for (const auto& [d, id] : hnsw.search(q, 10, 200))
            for (const auto& t : truth) correct += (t.id == static_cast<std::uint64_t>(id));
    }
    EXPECT_GE(correct, 450);  // at least 90% of 500
}

TEST(HNSW, RemovedPointsAreNotReturned) {
    HNSWIndex index;
    index.add({1, 0});
    index.add({1, 1});
    index.add({0, 1});
    EXPECT_TRUE(index.remove(0));
    EXPECT_FALSE(index.remove(0));
    EXPECT_FALSE(index.remove(99));
    auto r = index.search({1, 0}, 2, 1);
    ASSERT_EQ(r.size(), 2u);
    EXPECT_EQ(r[0].second, 1);
    EXPECT_EQ(r[1].second, 2);
}
