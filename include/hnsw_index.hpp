#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>
#include <cstdint>
#include <cstdio>

// HNSW: the same graph as NSWIndex, plus sparse upper layers for long jumps.
class HNSWIndex {
public:
    using Vec = std::vector<float>;
    using Item = std::pair<float, int>;  // {distance, id}

    // diverse = pick neighbours in different directions
    explicit HNSWIndex(bool diverse = true) : diverse_(diverse) {}

    int add(Vec v) {
        if (!data_.empty() && v.size() != data_[0].size())
            throw std::invalid_argument("wrong dimension");
        normalize(v);
        int id = data_.size();
        int level = randomLevel();
        data_.push_back(std::move(v));
        deleted_.push_back(false);
        links_.emplace_back(level + 1);  // one link list per layer
        const Vec& q = data_[id];

        if (id == 0) {
            top_ = level;
            entry_ = 0;
            return id;
        }

        int cur = descend(q, level);
        for (int l = std::min(level, top_); l >= 0; l--) {
            auto near = searchLayer(q, cur, kEf, l);
             for (int other : choose(near, l == 0 ? 2 * kLinks : kLinks)) {
                links_[id][l].push_back(other);
                links_[other][l].push_back(id);
                trim(other, l);
            }
            cur = near[0].second;  // start the next layer from here
        }
        if (level > top_) {
            top_ = level;
            entry_ = id;
        }
        return id;
    }
        // writes the whole index to a file; false if a write fails
    bool save(std::FILE* f) const {
        bool ok = true;
        auto put = [&](const void* p, std::size_t bytes) {
            ok = ok && std::fwrite(p, 1, bytes, f) == bytes;
        };
        auto putNumber = [&](std::int32_t x) { put(&x, sizeof x); };

        std::int32_t dim = data_.empty() ? 0 : data_[0].size();
        putNumber(data_.size());
        putNumber(dim);
        putNumber(top_);
        putNumber(entry_);
        for (std::size_t id = 0; id < data_.size(); id++) {
            put(data_[id].data(), dim * sizeof(float));
            putNumber(deleted_[id]);
            putNumber(links_[id].size());  // number of layers
            for (const auto& list : links_[id]) {
                putNumber(list.size());
                put(list.data(), list.size() * sizeof(int));
            }
        }
        return ok;
    }

    // reads what save wrote, into an empty index; false if the file is broken
    bool load(std::FILE* f) {
        auto get = [&](void* p, std::size_t bytes) { return std::fread(p, 1, bytes, f) == bytes; };
        std::int32_t n, dim, top, entry;
        if (!get(&n, 4) || !get(&dim, 4) || !get(&top, 4) || !get(&entry, 4)) return false;
        if (n < 0 || dim < 0 || dim > 100000) return false;

        for (int id = 0; id < n; id++) {
            Vec v(dim);
            std::int32_t deleted, layers;
            if (!get(v.data(), dim * sizeof(float)) || !get(&deleted, 4) || !get(&layers, 4) ||
                layers < 1 || layers > 64)
                return false;
            data_.push_back(std::move(v));
            deleted_.push_back(deleted != 0);
            links_.emplace_back(layers);
            for (auto& list : links_.back()) {
                std::int32_t size;
                if (!get(&size, 4) || size < 0 || size > 1000) return false;
                list.resize(size);
                if (!get(list.data(), size * sizeof(int))) return false;
            }
        }
        top_ = top;
        entry_ = entry;
        return true;
    }
    int count() const { return data_.size(); } 
    bool contains(int id) const {
        return id >= 0 && id < (int)data_.size() && !deleted_[id];
    }

    // marks a point as deleted: it stays in the graph but is never returned
    bool remove(int id) {
        if (id < 0 || id >= (int)data_.size() || deleted_[id]) return false;
        deleted_[id] = true;
        return true;
    }

    std::vector<Item> search(Vec q, int k, int ef) const {
        if (data_.empty() || k <= 0) return {};
        if (q.size() != data_[0].size()) throw std::invalid_argument("wrong dimension");
        normalize(q);
        auto found = searchLayer(q, descend(q, 0), std::max(ef, k), 0, true);
        if ((int)found.size() > k) found.resize(k);
        return found;
    }

private:
    static constexpr int kLinks = 8;
    static constexpr int kEf = 64;

    static void normalize(Vec& v) {
        float len = 0;
        for (float x : v) len += x * x;
        len = std::sqrt(len);
        if (len == 0) throw std::invalid_argument("zero vector");
        for (float& x : v) x /= len;
    }

    static float distance(const Vec& a, const Vec& b) {
        float dot = 0;
        for (std::size_t i = 0; i < a.size(); i++) dot += a[i] * b[i];
        return 1 - dot;
    }

    // most points stay on layer 0; each higher layer has about 1/8 as many
    int randomLevel() {
        std::uniform_real_distribution<double> u(0.0, 1.0);
        return static_cast<int>(-std::log(1.0 - u(rng_)) / std::log(kLinks));
    }

    // greedy search from the top, stopping just above the target layer
    int descend(const Vec& q, int target) const {
        int cur = entry_;
        for (int l = top_; l > target; l--) cur = searchLayer(q, cur, 1, l)[0].second;
        return cur;
    }

    // near must be sorted, closest first
    std::vector<int> choose(const std::vector<Item>& near, int limit) const {
        std::vector<int> picked;
        for (const auto& [d, c] : near) {
            if ((int)picked.size() == limit) break;
            bool keep = true;
            if (diverse_) {
                // skip c if it is closer to a picked point than to us
                for (int p : picked) {
                    if (distance(data_[c], data_[p]) < d) {
                        keep = false;
                        break;
                    }
                }
            }
            if (keep) picked.push_back(c);
        }
        return picked;
    }

    void trim(int id, int l) {
        auto& list = links_[id][l];
        int maxLinks = (l == 0) ? 2 * kLinks : kLinks;
        if ((int)list.size() <= maxLinks) return;
        std::vector<Item> near;
        for (int other : list) near.push_back({distance(data_[id], data_[other]), other});
        std::sort(near.begin(), near.end());
        list = choose(near, maxLinks);
    }

    std::vector<Item> searchLayer(const Vec& q, int from, int ef, int l,
                                  bool hideDeleted = false) const {
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> toExplore;
        std::priority_queue<Item> best;
        std::vector<bool> visited(data_.size(), false);

        Item start = {distance(q, data_[from]), from};
        toExplore.push(start);
        if (!hideDeleted || !deleted_[from]) best.push(start);
        visited[from] = true;

        while (!toExplore.empty()) {
            auto [dist, cur] = toExplore.top();
            toExplore.pop();
            if ((int)best.size() == ef && dist > best.top().first) break;

            for (int next : links_[cur][l]) {
                if (visited[next]) continue;
                visited[next] = true;
                float d = distance(q, data_[next]);
                if ((int)best.size() < ef || d < best.top().first) {
                    toExplore.push({d, next});
                    // deleted points are still paths to other points
                    if (!hideDeleted || !deleted_[next]) best.push({d, next});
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
    std::vector<std::vector<std::vector<int>>> links_;  // [id][layer]
    std::mt19937 rng_{7};
    int top_ = 0;
    int entry_ = 0;
    bool diverse_;
    std::vector<bool> deleted_;
};
