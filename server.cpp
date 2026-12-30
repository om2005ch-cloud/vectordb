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

#include "thread_pool.hpp"
#include "vector_db.hpp"

// turns one line of text into a database action
std::string handle(VectorDB& db, std::shared_mutex& dbLock, const std::string& line) {
    std::istringstream in(line);
    std::string command;
    in >> command;

    // many searches may run together, but a change must be alone
    std::shared_lock reading(dbLock, std::defer_lock);
    std::unique_lock writing(dbLock, std::defer_lock);
    if (command == "SEARCH") reading.lock();
    else writing.lock();

    if (command == "DELETE") {
        int id;
        if (in >> id && db.remove(id)) return "OK\n";
        return "ERROR not found\n";
    }

    std::vector<float> v;
    for (float x; in >> x;) v.push_back(x);

    if (command == "ADD") return "OK id=" + std::to_string(db.add(v)) + "\n";
    if (command == "SEARCH") {
        if (v.size() != 3) return "ERROR need 3 numbers\n";
        std::string out;
        for (const auto& [distance, id] : db.search(v, 3))
            out += "id=" + std::to_string(id) + " score=" + std::to_string(1 - distance) + "\n";
        return out.empty() ? "no results\n" : out;
    }
    return "ERROR unknown command\n";
}

int main() {
    VectorDB db("data.wal", 3);  // vectors of 3 numbers
    int server = socket(AF_INET, SOCK_STREAM, 0);  // get a phone
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // only this computer
    addr.sin_port = htons(8080);                    // the phone number

    if (bind(server, (sockaddr*)&addr, sizeof addr) < 0 || listen(server, 10) < 0) {
        perror("server");
        return 1;
    }
    std::cout << "listening on port 8080\n";

    std::shared_mutex dbLock;
    ThreadPool pool(4);

    while (true) {
        int client = accept(server, nullptr, nullptr);  // pick up a call
        if (client < 0) continue;

        // give up on a caller who stays silent for 10 seconds
        timeval wait{10, 0};
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof wait);

        pool.submit([client, &db, &dbLock] {
            std::string line;
            char c;
            while (line.size() < 1000 && recv(client, &c, 1, 0) == 1 && c != '\n') line += c;

            std::string reply;
            try {
                reply = handle(db, dbLock, line);
            } catch (const std::exception& e) {
                reply = std::string("ERROR ") + e.what() + "\n";
            }
            send(client, reply.data(), reply.size(), MSG_NOSIGNAL);
            close(client);  // hang up
        });
    }
}
