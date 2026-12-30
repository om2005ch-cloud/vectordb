#include <iostream>
#include <string>
#include <vector>
#include "hnsw_index.hpp"
#include "hybrid.hpp"
#include "keyword_index.hpp"

int main() {
    std::vector<std::string> docs = {"Swiggy food order", "Uber ride to airport",
                                     "Electricity bill payment", "Zomato dinner order"};
    // made-up numbers: {food, travel, bills}
    std::vector<std::vector<float>> vecs = {{1, 0, 0.1f}, {0.1f, 1, 0}, {0, 0.1f, 1}, {0.9f, 0.2f, 0}};

    KeywordIndex words;
    HNSWIndex meaning;
    for (std::size_t i = 0; i < docs.size(); i++) {
        words.add(docs[i]);
        meaning.add(vecs[i]);
    }

    auto run = [&](const std::string& text, const std::vector<float>& vec) {
        std::vector<int> a, b;
        for (const auto& [score, id] : words.search(text, 3)) a.push_back(id);
        for (const auto& [distance, id] : meaning.search(vec, 3, 10)) b.push_back(id);
        std::cout << "search: " << text << '\n';
        for (const auto& [score, id] : fuse(a, b, 2)) std::cout << "  " << docs[id] << '\n';
    };

    run("meal", {1, 0, 0});           // only meaning can help
    run("zomato", {1, 0, 0});         // both help
}
