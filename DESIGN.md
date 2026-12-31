# Design

## Goal
A small vector database, built to learn how databases work.

## Request flow
- ADD: server -> Ollama (384 numbers) -> write-ahead log -> HNSW -> keyword index
- SEARCH: server -> Ollama -> HNSW and BM25 -> rank fusion -> saved text

## Decisions
| Choice | Why | Cost |
|---|---|---|
| HNSW | Much faster than checking every vector | Can miss results |
| 8 links, 16 on the bottom layer | Recall rose from 94.9% to 98.1% at ef=200 | Slower search and build |
| Delete only marks a point | Keeps graph paths intact | Memory is not freed |
| fsync on every write | Confirmed writes survive a crash | Slow adds |
| Snapshot plus log | Fast restart | Log is never trimmed |
| Read/write lock | Searches run together | A write blocks everyone |
| Rank fusion | BM25 and cosine scores have different scales | Ignores score gaps |

## Results
- Matches FAISS on recall on 20,000 random vectors; FAISS searches faster.
- Restart with 5,000 items: 7.9 s without a snapshot, 0.007 s with one.

## Limitations
- Everything is held in memory
- One server, no replication
- No authentication or user separation
- Snapshot is taken only when the server starts
- Tested only with small data

## Next
Replication, periodic snapshots, faster distance calculation.