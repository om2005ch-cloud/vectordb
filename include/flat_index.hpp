#pragma once
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

struct SearchResult {
    std::uint64_t id;
    float score;  // cosine similarity: higher means closer
};

// Exact search: compares the query with every stored vector.
class FlatIndex {
public:
    explicit FlatIndex(std::size_t dim);

    // false if the id already exists
    bool add(std::uint64_t id, std::vector<float> vec);
    // false if the id is not found
    bool remove(std::uint64_t id);
    std::vector<SearchResult> search(std::vector<float> query, std::size_t k) const;
    std::size_t size() const { return data_.size(); }

private:
    // checks the size and scales the vector to length 1
    void normalize(std::vector<float>& v) const;

    std::size_t dim_;
    std::unordered_map<std::uint64_t, std::vector<float>> data_;
};
