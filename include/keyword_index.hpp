#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Finds documents by the words in them, ranked with BM25.
class KeywordIndex {
public:
    // ids are 0, 1, 2, ... in the order added
    int add(const std::string& text) {
        int id = lengths_.size();
        auto words = split(text);
        for (const auto& w : words) index_[w][id]++;
        lengths_.push_back(words.size());
        totalWords_ += words.size();
        return id;
    }

    // {score, id}, best first
    std::vector<std::pair<double, int>> search(const std::string& query, int k) const {
        std::unordered_map<int, double> scores;
        double n = lengths_.size();
        double average = n > 0 ? totalWords_ / n : 0;
        for (const auto& w : split(query)) {
            auto it = index_.find(w);
            if (it == index_.end()) continue;
            double df = it->second.size();  // documents containing the word
            double idf = std::log(1 + (n - df + 0.5) / (df + 0.5));  // rare = important
            for (const auto& [id, count] : it->second) {
                double norm = 1.2 * (0.25 + 0.75 * lengths_[id] / average);
                scores[id] += idf * count * 2.2 / (count + norm);
            }
        }
        std::vector<std::pair<double, int>> result;
        for (const auto& [id, score] : scores) result.push_back({score, id});
        std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
            return a.first != b.first ? a.first > b.first : a.second < b.second;
        });
        if ((int)result.size() > k) result.resize(k);
        return result;
    }

private:
    // lower-case words; anything else separates them
    static std::vector<std::string> split(const std::string& text) {
        std::vector<std::string> words;
        std::string word;
        for (unsigned char c : text) {
            if (std::isalnum(c)) word += std::tolower(c);
            else if (!word.empty()) {
                words.push_back(word);
                word.clear();
            }
        }
        if (!word.empty()) words.push_back(word);
        return words;
    }

    std::unordered_map<std::string, std::unordered_map<int, int>> index_;  // word -> {id: count}
    std::vector<int> lengths_;
    double totalWords_ = 0;
};
