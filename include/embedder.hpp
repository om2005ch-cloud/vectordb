#pragma once
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// Sends text to Ollama and returns its embedding.
inline std::vector<float> embed(const std::string& text) {
    // 1. put the text inside JSON; quotes and backslashes need a \ before them
    std::string safe;
    for (char c : text) {
        if (c == '"' || c == '\\') safe += '\\';
        if (static_cast<unsigned char>(c) >= 32) safe += c;  // skip control characters
    }
    std::string body = "{\"model\":\"all-minilm\",\"input\":\"" + safe + "\"}";
    std::string request =
        "POST /api/embed HTTP/1.0\r\n"
        "Host: 127.0.0.1\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;

    // 2. call Ollama on port 11434
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(11434);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(sock, (sockaddr*)&addr, sizeof addr) < 0 ||
        send(sock, request.data(), request.size(), MSG_NOSIGNAL) != (ssize_t)request.size()) {
        close(sock);
        throw std::runtime_error("cannot reach Ollama");
    }

    // 3. read the whole reply until Ollama hangs up
    std::string reply;
    char buffer[4096];
    for (ssize_t n; (n = recv(sock, buffer, sizeof buffer, 0)) > 0;) reply.append(buffer, n);
    close(sock);

    // 4. pick out the numbers between [[ and ]]
    auto start = reply.find("\"embeddings\":[[");
    if (start == std::string::npos) throw std::runtime_error("Ollama returned no embedding");
    start += 15;
    auto end = reply.find(']', start);
    if (end == std::string::npos) throw std::runtime_error("reply was cut off");

    std::istringstream numbers(reply.substr(start, end - start));
    std::vector<float> result;
    std::string one;
    while (std::getline(numbers, one, ',')) result.push_back(std::stof(one));
    return result;
}