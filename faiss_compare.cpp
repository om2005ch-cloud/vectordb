#include <faiss/IndexFlat.h>
#include <faiss/IndexHNSW.h>
#include <omp.h>

#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

#include "hnsw_index.hpp"

int main() {
    const int n = 20000, dim = 32, queries = 1000, k = 10;
    omp_set_num_threads(1);  // one core each, so the race is fair

    // 1. make random vectors of length 1
    std::mt19937 rng(42);
    std::normal_distribution<float> dist;
    auto randomVec = [&] {
        std::vector<float> v(dim);
        float len = 0;
        for (float& x : v) {
            x = dist(rng);
            len += x * x;
        }
        for (float& x : v) x /= std::sqrt(len);
        return v;
    };

    std::vector<float> data, qs;
    for (int i = 0; i < n; i++)
        for (float x : randomVec()) data.push_back(x);
    for (int i = 0; i < queries; i++)
        for (float x : randomVec()) qs.push_back(x);

    // 2. FAISS exact search gives the true answers
    faiss::IndexFlatIP exact(dim);
    exact.add(n, data.data());
    std::vector<float> scores(k * queries);
    std::vector<faiss::idx_t> truth(k * queries);
    exact.search(queries, qs.data(), k, scores.data(), truth.data());

    auto seconds = [](auto start) {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    };

    // 3. build both with the same settings: M = 8, construction ef = 64
    auto start = std::chrono::steady_clock::now();
    HNSWIndex mine;
    for (int i = 0; i < n; i++) mine.add({data.begin() + i * dim, data.begin() + (i + 1) * dim});
    std::cout << "build: mine " << seconds(start) << " s, ";

    start = std::chrono::steady_clock::now();
    faiss::IndexHNSWFlat theirs(dim, 8, faiss::METRIC_INNER_PRODUCT);
    theirs.hnsw.efConstruction = 64;
    theirs.add(n, data.data());
    std::cout << "faiss " << seconds(start) << " s\n";

    // how many of the true top 10 were found
    auto recall = [&](const std::vector<faiss::idx_t>& got) {
        int correct = 0;
        for (int q = 0; q < queries; q++)
            for (int i = 0; i < k; i++)
                for (int j = 0; j < k; j++) correct += (got[q * k + i] == truth[q * k + j]);
        return 100.0 * correct / (queries * k);
    };

    // 4. race them
    for (int ef : {10, 50, 200}) {
        std::vector<faiss::idx_t> got(k * queries, -1);

        start = std::chrono::steady_clock::now();
        for (int q = 0; q < queries; q++) {
            std::vector<float> query(qs.begin() + q * dim, qs.begin() + (q + 1) * dim);
            auto found = mine.search(query, k, ef);
            for (int i = 0; i < (int)found.size(); i++) got[q * k + i] = found[i].second;
        }
        double us = seconds(start) * 1e6 / queries;
        std::cout << "mine  ef=" << ef << "  " << us << " us  recall=" << recall(got) << "%\n";

        theirs.hnsw.efSearch = ef;
        start = std::chrono::steady_clock::now();
        for (int q = 0; q < queries; q++)  // one query at a time, like ours
            theirs.search(1, qs.data() + q * dim, k, scores.data(), got.data() + q * k);
        us = seconds(start) * 1e6 / queries;
        std::cout << "faiss ef=" << ef << "  " << us << " us  recall=" << recall(got) << "%\n";
    }
}