#include <chrono>
#include <iostream>
#include <random>
#include <vector>
#include "flat_index.hpp"
#include "nsw_index.hpp"

int main() {
    const int n = 20000, dim = 32, queries = 1000, k = 10;
    std::mt19937 rng(42);
    std::normal_distribution<float> dist;
    auto randomVec = [&] {
        std::vector<float> v(dim);
        for (float& x : v) x = dist(rng);
        return v;
    };

    FlatIndex flat(dim);
    NSWIndex graph;
    for (int i = 0; i < n; i++) {
        auto v = randomVec();
        flat.add(i, v);
        graph.add(v);
    }
    std::vector<std::vector<float>> qs;
    for (int i = 0; i < queries; i++) qs.push_back(randomVec());

    // average time of one search, in microseconds
    auto timeIt = [&](auto search) {
        std::size_t total = 0;
        auto start = std::chrono::steady_clock::now();
        for (const auto& q : qs) total += search(q);
        std::chrono::duration<double, std::micro> t = std::chrono::steady_clock::now() - start;
        if (total != static_cast<std::size_t>(queries * k)) std::cout << "(missing results) ";
        return t.count() / queries;
    };

    std::cout << "flat     " << timeIt([&](const auto& q) { return flat.search(q, k).size(); }) << " us\n";
    for (int ef : {10, 50, 200}) {
        std::cout << "ef=" << ef << "    "
                  << timeIt([&](const auto& q) { return graph.search(q, k, ef).size(); }) << " us\n";
    }
}
