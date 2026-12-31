#pragma once
#include <unistd.h>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "hnsw_index.hpp"

// HNSWIndex plus a write-ahead log: every change is written to disk first.
// Log records: 'A' + dim floats, or 'R' + int32 id.
class VectorDB {
public:
    VectorDB(const std::string& path, std::uint32_t dim) : dim_(dim) {
        replay(path);
        file_ = std::fopen(path.c_str(), "ab");  // append only
        if (!file_) throw std::runtime_error("cannot open log");
        // a new log starts with the dimension
        if (std::filesystem::file_size(path) == 0) {
            if (std::fwrite(&dim_, sizeof dim_, 1, file_) != 1 || std::fflush(file_) != 0)
                throw std::runtime_error("log write failed");
        }
    }
    ~VectorDB() { std::fclose(file_); }
    VectorDB(const VectorDB&) = delete;
    VectorDB& operator=(const VectorDB&) = delete;

        int add(const std::vector<float>& v, const std::string& text = "") {
        // check before logging, so a bad record never reaches the file
        float len = 0;
        for (float x : v) len += x * x;
        if (v.size() != dim_ || len == 0 || text.size() > kMaxText)
            throw std::invalid_argument("bad record");

        // record: the numbers, then the text length, then the text
        std::vector<char> data(dim_ * sizeof(float));
        std::memcpy(data.data(), v.data(), data.size());
        std::uint32_t size = text.size();
        const char* p = reinterpret_cast<const char*>(&size);
        data.insert(data.end(), p, p + sizeof size);
        data.insert(data.end(), text.begin(), text.end());
        write('T', data.data(), data.size());

        texts_.push_back(text);
        return index_.add(v);
    }

    // the sentence saved with this id
    const std::string& text(int id) const { return texts_.at(id); }
        int size() const { return texts_.size(); }  // includes deleted ids
    bool contains(int id) const { return index_.contains(id); }
    
    bool remove(int id) {
        if (!index_.contains(id)) return false;
        std::int32_t stored = id;
        write('R', &stored, sizeof stored);
        return index_.remove(id);
    }

    std::vector<HNSWIndex::Item> search(const std::vector<float>& q, int k, int ef = 50) const {
        return index_.search(q, k, ef);
    }



private:
    void write(char op, const void* data, std::size_t bytes) {
        std::vector<char> record{op};
        const char* p = static_cast<const char*>(data);
        record.insert(record.end(), p, p + bytes);
        // fflush hands it to the OS, fsync forces it onto the disk
        if (std::fwrite(record.data(), 1, record.size(), file_) != record.size() ||
            std::fflush(file_) != 0 || fsync(fileno(file_)) != 0)
            throw std::runtime_error("log write failed");
    }

    // rebuild the index by repeating every logged change
    void replay(const std::string& path) {
        std::FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) return;  // first run: no log yet

        std::uintmax_t good = 0;  // bytes of complete records
        std::uint32_t storedDim = 0;
        if (std::fread(&storedDim, sizeof storedDim, 1, f) == 1) {
            if (storedDim != dim_) {
                std::fclose(f);
                throw std::runtime_error("log has a different dimension");
            }
            good = sizeof storedDim;
            std::vector<float> v(dim_);
            for (int op; (op = std::fgetc(f)) != EOF;) {
                               std::int32_t id;
                std::uint32_t size;
                std::string text;
                if (op == 'T' && std::fread(v.data(), sizeof(float), dim_, f) == dim_ &&
                    std::fread(&size, sizeof size, 1, f) == 1 && size <= kMaxText &&
                    (text.resize(size), std::fread(text.data(), 1, size, f) == size)) {
                    index_.add(v);
                    texts_.push_back(text);
                    good += 1 + dim_ * sizeof(float) + sizeof size + size;
                } else if (op == 'A' && std::fread(v.data(), sizeof(float), dim_, f) == dim_) {
                    index_.add(v);  // old record without text
                    texts_.push_back("");
                    good += 1 + dim_ * sizeof(float);
                } else if (op == 'R' && std::fread(&id, sizeof id, 1, f) == 1) {
                    index_.remove(id);
                    good += 1 + sizeof id;
                } else {
                    break;  // half-written record from a crash
                }
            }
        }
        std::fclose(f);
        std::filesystem::resize_file(path, good);  // cut off the broken tail
    }
        static constexpr std::uint32_t kMaxText = 10000;
    std::vector<std::string> texts_;  // texts_[id]
    std::uint32_t dim_;
    HNSWIndex index_;
    std::FILE* file_ = nullptr;
};
