#pragma once

#include <arpa/inet.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <deque>
#include <mutex>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include <thread>
#include <unistd.h>
#include <vector>

class ChatNetwork {
public:
    ChatNetwork()
        : running(false), connected(false), hosting(false), serverSocket(-1), clientSocket(-1) {}

    ~ChatNetwork() {
        stop();
    }

    bool host(uint16_t port, std::string& status) {
        stop();
        serverSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket < 0) {
            status = "Error: cannot create server socket.";
            return false;
        }

        int reuse = 1;
        setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);

        if (bind(serverSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
            close(serverSocket);
            serverSocket = -1;
            status = "Error: cannot bind server socket.";
            return false;
        }

        if (listen(serverSocket, 10) < 0) {
            close(serverSocket);
            serverSocket = -1;
            status = "Error: cannot listen on port.";
            return false;
        }

        running = true;
        hosting = true;
        connected = true;
        status = "Hosting chat on port " + std::to_string(port) + ".";
        addMessage("[Network] Hosting chat on port " + std::to_string(port) + ".");
        threads.emplace_back(&ChatNetwork::serverAcceptLoop, this);
        return true;
    }

    bool join(const std::string& host, uint16_t port, std::string& status) {
        stop();
        clientSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (clientSocket < 0) {
            status = "Error: cannot create client socket.";
            return false;
        }

        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(port);
        if (inet_pton(AF_INET, host.c_str(), &serverAddr.sin_addr) != 1) {
            close(clientSocket);
            clientSocket = -1;
            status = "Error: invalid server address.";
            return false;
        }

        if (connect(clientSocket, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) < 0) {
            close(clientSocket);
            clientSocket = -1;
            status = "Error: cannot connect to server.";
            return false;
        }

        running = true;
        hosting = false;
        connected = true;
        status = "Connected to chat server.";
        addMessage("[Network] Connected to " + host + ":" + std::to_string(port));
        threads.emplace_back(&ChatNetwork::clientReceiveLoop, this);
        return true;
    }

    void stop() {
        if (!running && !connected) {
            return;
        }

        running = false;
        connected = false;
        hosting = false;

        if (serverSocket >= 0) {
            close(serverSocket);
            serverSocket = -1;
        }

        if (clientSocket >= 0) {
            close(clientSocket);
            clientSocket = -1;
        }

        std::lock_guard<std::mutex> lock(clientMutex);
        for (int socket : clientSockets) {
            close(socket);
        }
        clientSockets.clear();

        for (auto& thread : threads) {
            if (thread.joinable()) {
                thread.join();
            }
        }
        threads.clear();
        addMessage("[Network] Disconnected.");
    }

    bool isConnected() const {
        return connected;
    }

    bool isHosting() const {
        return hosting;
    }

    void sendMessage(const std::string& pseudo, const std::string& message) {
        if (message.empty()) {
            return;
        }

        std::string formatted = pseudo + ": " + message + "\n";
        if (hosting) {
            broadcast(formatted);
            addMessage(formatted.substr(0, formatted.size() - 1));
            return;
        }

        if (clientSocket < 0) {
            return;
        }

        ssize_t totalSent = 0;
        ssize_t length = static_cast<ssize_t>(formatted.size());
        while (totalSent < length) {
            ssize_t sent = send(clientSocket, formatted.c_str() + totalSent, length - totalSent, 0);
            if (sent <= 0) {
                addMessage("[Network] Error sending message.");
                stop();
                return;
            }
            totalSent += sent;
        }
    }

    std::vector<std::string> getMessages() {
        std::lock_guard<std::mutex> lock(messagesMutex);
        return std::vector<std::string>(messages.begin(), messages.end());
    }

private:
    void serverAcceptLoop() {
        while (running) {
            sockaddr_in clientAddr{};
            socklen_t clientLen = sizeof(clientAddr);
            int clientFd = accept(serverSocket, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
            if (clientFd < 0) {
                if (!running) {
                    break;
                }
                continue;
            }
            {
                std::lock_guard<std::mutex> lock(clientMutex);
                clientSockets.push_back(clientFd);
            }
            char address[INET_ADDRSTRLEN] = "";
            inet_ntop(AF_INET, &clientAddr.sin_addr, address, sizeof(address));
            addMessage(std::string("[Network] Client connected: ") + address + ":" + std::to_string(ntohs(clientAddr.sin_port)));
            threads.emplace_back(&ChatNetwork::serverClientReceiveLoop, this, clientFd);
        }
    }

    void serverClientReceiveLoop(int clientFd) {
        std::string buffer;
        char temp[512];
        while (running) {
            ssize_t count = recv(clientFd, temp, sizeof(temp), 0);
            if (count <= 0) {
                break;
            }
            buffer.append(temp, count);
            size_t pos;
            while ((pos = buffer.find('\n')) != std::string::npos) {
                std::string line = buffer.substr(0, pos);
                buffer.erase(0, pos + 1);
                if (!line.empty()) {
                    broadcast(line + "\n", clientFd);
                    addMessage(line);
                }
            }
        }
        {
            std::lock_guard<std::mutex> lock(clientMutex);
            clientSockets.erase(std::remove(clientSockets.begin(), clientSockets.end(), clientFd), clientSockets.end());
        }
        close(clientFd);
        addMessage("[Network] A client disconnected.");
    }

    void clientReceiveLoop() {
        std::string buffer;
        char temp[512];
        while (running) {
            ssize_t count = recv(clientSocket, temp, sizeof(temp), 0);
            if (count <= 0) {
                break;
            }
            buffer.append(temp, count);
            size_t pos;
            while ((pos = buffer.find('\n')) != std::string::npos) {
                std::string line = buffer.substr(0, pos);
                buffer.erase(0, pos + 1);
                if (!line.empty()) {
                    addMessage(line);
                }
            }
        }
        if (clientSocket >= 0) {
            close(clientSocket);
            clientSocket = -1;
        }
        connected = false;
        running = false;
        addMessage("[Network] Disconnected from server.");
    }

    void broadcast(const std::string& text, int excludeFd = -1) {
        std::lock_guard<std::mutex> lock(clientMutex);
        for (int socket : clientSockets) {
            if (socket == excludeFd) {
                continue;
            }
            ssize_t totalSent = 0;
            ssize_t length = static_cast<ssize_t>(text.size());
            while (totalSent < length) {
                ssize_t sent = send(socket, text.c_str() + totalSent, length - totalSent, 0);
                if (sent <= 0) {
                    break;
                }
                totalSent += sent;
            }
        }
    }

    void addMessage(const std::string& text) {
        std::lock_guard<std::mutex> lock(messagesMutex);
        std::string line = text;
        if (!line.empty() && line.back() == '\n') {
            line.pop_back();
        }
        messages.push_back(line);
        if (messages.size() > 200) {
            messages.pop_front();
        }
    }

    std::atomic<bool> running;
    std::atomic<bool> connected;
    std::atomic<bool> hosting;
    int serverSocket;
    int clientSocket;
    std::vector<int> clientSockets;
    std::vector<std::thread> threads;
    std::deque<std::string> messages;
    std::mutex messagesMutex;
    std::mutex clientMutex;
};
