#include <chrono>
#include <filesystem>
#include <iostream>
#include <random>
#include <vector>
#include "vector_db.hpp"

int main() {
    const int n = 5000, dim = 384;
    std::filesystem::remove("bench.wal");  // start fresh
    std::mt19937 rng(42);
    std::normal_distribution<float> dist;
    {
        VectorDB db("bench.wal", dim);
        std::vector<float> v(dim);
        for (int i = 0; i < n; i++) {
            for (float& x : v) x = dist(rng);
            db.add(v, "item");
        }
        db.checkpoint(); 
    }  // closed, like stopping the server

    auto start = std::chrono::steady_clock::now();
    VectorDB db("bench.wal", dim);  // restart: replays the log
    std::chrono::duration<double> t = std::chrono::steady_clock::now() - start;

    std::cout << "restart with " << db.size() << " items took " << t.count() << " s\n";
    std::cout << "log size: " << std::filesystem::file_size("bench.wal") / 1e6 << " MB\n";
}