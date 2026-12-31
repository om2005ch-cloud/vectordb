#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cstdio>
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <vector>

#include "embedder.hpp"
#include "hybrid.hpp"
#include "keyword_index.hpp"
#include "thread_pool.hpp"
#include "vector_db.hpp"

// finds the best 3 items using both words and meaning
std::string search(const VectorDB& db, const KeywordIndex& words,
                   const std::string& query, const std::vector<float>& v) {
    std::vector<int> byWords, byMeaning;
    for (const auto& [score, id] : words.search(query, db.size()))
        if (db.contains(id) && byWords.size() < 10) byWords.push_back(id);
    for (const auto& [distance, id] : db.search(v, 10)) byMeaning.push_back(id);

    std::string out;
    for (const auto& [score, id] : fuse(byWords, byMeaning, 3))
        out += db.text(id) + "  (id=" + std::to_string(id) + ")\n";
    return out.empty() ? "no results\n" : out;
}

// turns one line of text into a database action
std::string handle(VectorDB& db, KeywordIndex& words, std::shared_mutex& dbLock,
                   const std::string& line) {
    std::istringstream in(line);
    std::string command, rest;
    in >> command >> std::ws;
    std::getline(in, rest);  // everything after the command
    if (!rest.empty() && rest.back() == '\r') rest.pop_back();
    if (rest.empty()) return "ERROR nothing after the command\n";

    if (command == "ADD") {
        auto v = embed(rest);  // slow, so done before locking
        std::unique_lock lock(dbLock);
        int id = db.add(v, rest);
        words.add(rest);
        return "OK id=" + std::to_string(id) + "\n";
    }
    if (command == "SEARCH") {
        auto v = embed(rest);
        std::shared_lock lock(dbLock);
        return search(db, words, rest, v);
    }
    if (command == "DELETE") {
        int id = std::stoi(rest);
        std::unique_lock lock(dbLock);
        return db.remove(id) ? "OK\n" : "ERROR not found\n";
    }
    return "ERROR unknown command\n";
}

int main() {
    VectorDB db("words.wal", 384);  // all-minilm gives 384 numbers
    KeywordIndex words;             // rebuilt from the saved text
    for (int id = 0; id < db.size(); id++) words.add(db.text(id));
     db.checkpoint();

    int server = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(8080);

    if (bind(server, (sockaddr*)&addr, sizeof addr) < 0 || listen(server, 10) < 0) {
        perror("server");
        return 1;
    }
    std::cout << "listening on port 8080" << std::endl;

    std::shared_mutex dbLock;
    ThreadPool pool(4);

    while (true) {
        int client = accept(server, nullptr, nullptr);
        if (client < 0) continue;

        timeval wait{10, 0};
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);

        pool.submit([client, &db, &words, &dbLock] {
            std::string line;
            char c;
            while (line.size() < 1000 && recv(client, &c, 1, 0) == 1 && c != '\n') line += c;

            std::string reply;
            try {
                reply = handle(db, words, dbLock, line);
            } catch (const std::exception& e) {
                reply = std::string("ERROR ") + e.what() + "\n";
            }
            send(client, reply.data(), reply.size(), MSG_NOSIGNAL);
            close(client);
        });
    }
}