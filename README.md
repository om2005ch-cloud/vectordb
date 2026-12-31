# vectordb

A small vector database in C++20 that searches text by words and meaning.
Built to learn how databases work.

## Features
- Exact search (FlatIndex) and approximate search (HNSW)
- Hybrid search: BM25 keywords combined with embeddings
- Write-ahead log, so data survives restarts
- TCP server with a thread pool
- Embeddings from all-minilm through Ollama

## How it works
    client -> server -> Ollama (text to 384 numbers)
                     -> VectorDB (write-ahead log + HNSW)
                     -> KeywordIndex (BM25)

## Build and test
    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

## Run the server
Start Ollama, then:

    g++ -std=c++20 -pthread -Iinclude server.cpp -o server
    ./server

In another terminal:

    echo "ADD Swiggy food order" | nc -N 127.0.0.1 8080
    echo "SEARCH meal" | nc -N 127.0.0.1 8080

## HNSW results
20,000 random vectors, 32 dimensions, 1,000 queries, top 10.

| ef  | Time per query | Recall |
|-----|----------------|--------|
| 10  | 23 us          | 29.9%  |
| 50  | 72 us          | 68.7%  |
| 200 | 279 us         | 94.9%  |

## Comparison with FAISS
Same data as above, M = 8, construction ef = 64, one thread.

| ef  | Mine             | FAISS            |
|-----|------------------|------------------|
| 10  | 36.6%, 30 us     | 36.6%, 24 us     |
| 50  | 77.7%, 95 us     | 76.9%, 62 us     |
| 200 | 98.1%, 323 us    | 97.8%, 261 us    |

## Limitations
- Vectors are held in memory
- No snapshots or replication yet
- Local connections only, with no authentication
- Slower than FAISS at search