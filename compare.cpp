#include <chrono>
#include <iostream>
#include <random>
#include <vector>
#include "flat_index.hpp"
#include "hnsw_index.hpp"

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
    HNSWIndex closest(false);
    HNSWIndex diverse(true);
    for (int i = 0; i < n; i++) {
        auto v = randomVec();
        flat.add(i, v);
        closest.add(v);
        diverse.add(v);
    }

    std::vector<std::vector<float>> qs;
    std::vector<std::vector<SearchResult>> truth;
    for (int i = 0; i < queries; i++) {
        qs.push_back(randomVec());
        truth.push_back(flat.search(qs.back(), k));
    }

    auto report = [&](const char* name, const auto& index, int ef) {
        std::vector<std::vector<std::pair<float, int>>> got;
        got.reserve(queries);
        auto start = std::chrono::steady_clock::now();
        for (const auto& q : qs) got.push_back(index.search(q, k, ef));
        std::chrono::duration<double, std::micro> t = std::chrono::steady_clock::now() - start;

        int correct = 0;
        for (int i = 0; i < queries; i++)
            for (const auto& [d, id] : got[i])
                for (const auto& r : truth[i]) correct += (r.id == (std::uint64_t)id);

        std::cout << name << " ef=" << ef << "  " << t.count() / queries << " us  recall="
                  << 100.0 * correct / (queries * k) << "%\n";
    };

    for (int ef : {10, 50, 200}) {
        report("closest ", closest, ef);
        report("diverse ", diverse, ef);
    }
}
