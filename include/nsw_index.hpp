    
    #pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

// One layer of HNSW: a graph that links each new point to its closest ones.
class NSWIndex {
public:
    using Vec = std::vector<float>;
    using Item = std::pair<float, int>;  // {distance, id}

    // adds a point and returns its id (0, 1, 2, ...)
    int add(Vec v) {
        normalize(v);
        int id = data_.size();
        std::vector<Item> near;
        if (id > 0) near = searchGraph(v, kEf);
        data_.push_back(std::move(v));
        links_.emplace_back();
        for (int i = 0; i < (int)near.size() && i < kLinks; i++) {
            int other = near[i].second;
            links_[id].push_back(other);
            links_[other].push_back(id);
            trim(other);
        }
        return id;
    }

    // closest first; ef = how many options to remember
    std::vector<Item> search(Vec q, int k, int ef) const {
        if (data_.empty()) return {};
        normalize(q);
        auto found = searchGraph(q, std::max(ef, k));
        if ((int)found.size() > k) found.resize(k);
        return found;
    }

private:
    static constexpr int kLinks = 8;      // links made by a new point
    static constexpr int kMaxLinks = 16;  // most links a point can keep
    static constexpr int kEf = 64;        // ef used while adding

    static void normalize(Vec& v) {
        float len = 0;
        for (float x : v) len += x * x;
        len = std::sqrt(len);
        for (float& x : v) x /= len;
    }

    // cosine distance: smaller means closer
    static float distance(const Vec& a, const Vec& b) {
        float dot = 0;
        for (std::size_t i = 0; i < a.size(); i++) dot += a[i] * b[i];
        return 1 - dot;
    }

    // drop the farthest link if a point has too many
    void trim(int id) {
        auto& l = links_[id];
        if ((int)l.size() <= kMaxLinks) return;
        std::sort(l.begin(), l.end(), [&](int a, int b) {
            return distance(data_[id], data_[a]) < distance(data_[id], data_[b]);
        });
        l.resize(kMaxLinks);
    }

    // the same loop as backup_demo.cpp
    std::vector<Item> searchGraph(const Vec& q, int ef) const {
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> toExplore;
        std::priority_queue<Item> best;
        std::vector<bool> visited(data_.size(), false);

        Item start = {distance(q, data_[0]), 0};
        toExplore.push(start);
        best.push(start);
        visited[0] = true;

        while (!toExplore.empty()) {
            auto [dist, cur] = toExplore.top();
            toExplore.pop();
            if ((int)best.size() == ef && dist > best.top().first) break;

            for (int next : links_[cur]) {
                if (visited[next]) continue;
                visited[next] = true;
                float d = distance(q, data_[next]);
                if ((int)best.size() < ef || d < best.top().first) {
                    toExplore.push({d, next});
                    best.push({d, next});
                    if ((int)best.size() > ef) best.pop();
                }
            }
        }

        std::vector<Item> result;
        while (!best.empty()) {
            result.push_back(best.top());
            best.pop();
        }
        std::reverse(result.begin(), result.end());
        return result;
    }

    std::vector<Vec> data_;
    std::vector<std::vector<int>> links_;
};
