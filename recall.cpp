#include <iostream>
#include <random>
#include <vector>
#include "flat_index.hpp"
#include "nsw_index.hpp"

int main() {
    const int n = 5000, dim = 32, queries = 100, k = 10;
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

    for (int ef : {10, 50, 200}) {
        int correct = 0;
        for (const auto& q : qs) {
            auto truth = flat.search(q, k);
            for (const auto& [d, id] : graph.search(q, k, ef)) {
                for (const auto& t : truth) correct += (t.id == (std::uint64_t)id);
            }
        }
        std::cout << "ef=" << ef << "  recall=" << 100.0 * correct / (queries * k) << "%\n";
    }
}
