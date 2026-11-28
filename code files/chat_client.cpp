// chat_client.cpp - Assignment: multi-user chat client
// Two threads (R10, Section 11.3): the main thread reads the keyboard and
// sends lines; a second thread receives from the server and prints as it
// arrives. (As in chat_server.cpp, the manual's own code for this file
// did not extract from the PDF, so this is written from the stated
// requirements and design.)
#include <atomic>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include "net.hpp"

static std::mutex g_cout_mutex;
static std::atomic<bool> g_connected{true};

static void receiver_thread(socket_t sock) {
    std::string inbuf;
    char buf[1024];
    for (;;) {
        long long n = net::recv_some(sock, buf, sizeof buf);
        if (n <= 0) break; // server closed, or error
        inbuf.append(buf, static_cast<size_t>(n));
        size_t pos;
        while ((pos = inbuf.find('\n')) != std::string::npos) {
            std::string line = inbuf.substr(0, pos);
            inbuf.erase(0, pos + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::lock_guard<std::mutex> lock(g_cout_mutex);
            std::cout << line << "\n";
        }
    }
    g_connected = false;
    std::lock_guard<std::mutex> lock(g_cout_mutex);
    std::cout << "[Disconnected from server. Press Enter to exit.]\n";
}

int main(int argc, char** argv) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
    const char* port = (argc > 2) ? argv[2] : "6000";
    try {
        net::Runtime runtime;
        net::Socket s = net::tcp_connect(host, port);
        std::cout << "Connected to " << host << ":" << port
                  << ". Type /nick NAME, /who, /quit, or a chat message.\n";

        std::thread receiver(receiver_thread, s.get());

        std::string line;
        while (g_connected && std::getline(std::cin, line)) {
            line += "\n";
            if (!net::send_all(s.get(), line.data(), line.size())) break;
            if (line == "/quit\n") break;
        }

        net::shutdown_send(s.get()); // let the receiver thread's recv() unblock
        receiver.join();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
