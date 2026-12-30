#include "flat_index.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>

FlatIndex::FlatIndex(std::size_t dim) : dim_(dim) {}

void FlatIndex::normalize(std::vector<float>& v) const {
    if (v.size() != dim_) throw std::invalid_argument("wrong dimension");
    float len = std::sqrt(std::inner_product(v.begin(), v.end(), v.begin(), 0.0f));
    if (len == 0.0f) throw std::invalid_argument("zero vector");
    for (float& x : v) x /= len;
}

bool FlatIndex::add(std::uint64_t id, std::vector<float> vec) {
    normalize(vec);
    return data_.emplace(id, std::move(vec)).second;
}

bool FlatIndex::remove(std::uint64_t id) {
    return data_.erase(id) > 0;
}

std::vector<SearchResult> FlatIndex::search(std::vector<float> query, std::size_t k) const {
    normalize(query);
    std::vector<SearchResult> results;
    results.reserve(data_.size());
    // both vectors have length 1, so the dot product is the cosine similarity
    for (const auto& [id, vec] : data_) {
        float score = std::inner_product(query.begin(), query.end(), vec.begin(), 0.0f);
        results.push_back({id, score});
    }
    k = std::min(k, results.size());
    std::partial_sort(results.begin(), results.begin() + k, results.end(),
                      [](const SearchResult& a, const SearchResult& b) {
                          return a.score != b.score ? a.score > b.score : a.id < b.id;
                      });
    results.resize(k);
    return results;
}
