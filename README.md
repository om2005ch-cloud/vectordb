# vectordb

A small vector search engine in C++20, built to learn how vector databases work.

## Features
- Exact search using cosine similarity (FlatIndex)
- Approximate search with a basic HNSW index (HNSWIndex)
- GoogleTest tests

## Build and test
    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

## Results
20,000 random vectors, 32 dimensions, 1,000 queries, top 10.

| ef  | Time per query | Recall |
|-----|----------------|--------|
| 10  | 23 us          | 29.9%  |
| 50  | 72 us          | 68.7%  |
| 200 | 279 us         | 94.9%  |

A higher ef finds more true neighbours but takes longer.
Upper layers added less than 1 point of recall at this size.

## Not done yet
- Freeing memory of deleted points
- Saving to disk
- Server API
- Comparison with FAISS
