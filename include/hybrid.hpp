#pragma once
#include <algorithm>
#include <map>
#include <utility>
#include <vector>

// Reciprocal rank fusion: a document earns 1 / (60 + position) from each list.
// Takes ids ordered best first; returns {score, id}, best first.
inline std::vector<std::pair<double, int>> fuse(const std::vector<int>& byWords,
                                                const std::vector<int>& byMeaning, int k) {
    std::map<int, double> scores;
    for (const auto* list : {&byWords, &byMeaning})
        for (std::size_t i = 0; i < list->size(); i++) scores[(*list)[i]] += 1.0 / (61 + i);

    std::vector<std::pair<double, int>> result;
    for (const auto& [id, score] : scores) result.push_back({score, id});
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return a.first != b.first ? a.first > b.first : a.second < b.second;
    });
    if ((int)result.size() > k) result.resize(k);
    return result;
}
