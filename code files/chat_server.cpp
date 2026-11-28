// chat_server.cpp - Assignment: multi-user chat server
// One thread, select() over the listener + every connected client (R2).
// NOTE: the source manual (Section 11.4) said "copy the code below" but no
// code followed it in the extracted PDF, so this implements the server
// from the written requirements (R1-R11) and the design in Section 11.3.
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include "net.hpp"

constexpr int MAX_CLIENTS = 60;        // R1
constexpr size_t MAX_LINE = 1024;      // protocol limit

struct Client {
    socket_t sock;
    std::string name;
    std::string inbuf;   // partial data not yet a full line (R9)
};

static std::vector<Client> g_clients;

// ---- helpers ------------------------------------------------------------

static bool name_in_use(const std::string& name, socket_t except = INVALID_SOCK) {
    for (const auto& c : g_clients)
        if (c.sock != except && c.name == name) return true;
    return false;
}

static std::string next_default_name() {
    static int counter = 1;
    for (;;) {
        std::string candidate = "user" + std::to_string(counter++);
        if (!name_in_use(candidate)) return candidate;
    }
}

static bool valid_nick(const std::string& name) {
    if (name.empty() || name.size() > 16) return false;
    for (char c : name) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
    }
    return true;
}

// Send one line (adds \n) to a single client. Ignores failures (R: known limit).
static void send_line(socket_t s, const std::string& text) {
    std::string out = text + "\n";
    net::send_all(s, out.data(), out.size());
}

// Send to everyone except "except" (pass INVALID_SOCK to send to all).
static void broadcast(const std::string& text, socket_t except = INVALID_SOCK) {
    for (const auto& c : g_clients)
        if (c.sock != except) send_line(c.sock, text);
}

// ---- protocol -------------------------------------------------------------

static void handle_line(Client& client, std::string line) {
    // strip a trailing \r so telnet/ncat (which send \r\n) work too
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) return;

    if (line == "/quit") {
        net::close_socket(client.sock);
        client.sock = INVALID_SOCK; // mark for removal by the main loop
        return;
    }

    if (line == "/who") {
        std::string list = "Users:";
        for (const auto& c : g_clients) list += " " + c.name;
        send_line(client.sock, list);
        return;
    }

    if (line.rfind("/nick ", 0) == 0 || line.rfind("/nick", 0) == 0) {
        std::string new_name = (line.size() > 5) ? line.substr(6) : "";
        // trim a possible leading space left by substr(6) off "/nick "
        while (!new_name.empty() && new_name.front() == ' ') new_name.erase(new_name.begin());
        if (!valid_nick(new_name)) {
            send_line(client.sock, "Error: name must be 1-16 letters, digits, or _");
            return;
        }
        if (name_in_use(new_name, client.sock)) {
            send_line(client.sock, "Error: that name is in use");
            return;
        }
        std::string old_name = client.name;
        client.name = new_name;
        broadcast(old_name + " is now " + new_name);
        return;
    }

    if (!line.empty() && line[0] == '/') {
        send_line(client.sock, "Error: unknown command");
        return;
    }

    // ordinary chat text -> everyone else (R4)
    broadcast(client.name + ": " + line, client.sock);
}

// Pull complete lines out of a client's input buffer (handles merged/split lines, R9).
static void drain_lines(Client& client) {
    for (;;) {
        size_t pos = client.inbuf.find('\n');
        if (pos == std::string::npos) {
            if (client.inbuf.size() > MAX_LINE) {
                send_line(client.sock, "Error: line too long");
                net::close_socket(client.sock);
                client.sock = INVALID_SOCK;
            }
            return;
        }
        std::string line = client.inbuf.substr(0, pos);
        client.inbuf.erase(0, pos + 1);
        if (client.sock == INVALID_SOCK) return; // /quit already closed it
        handle_line(client, line);
        if (client.sock == INVALID_SOCK) return;
    }
}

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "6000";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        std::cout << "Chat server on port " << port << " (max " << MAX_CLIENTS << " clients)\n";

        for (;;) {
            fd_set read_set;
            FD_ZERO(&read_set);
            FD_SET(listener.get(), &read_set);
            socket_t max_fd = listener.get();

            for (const auto& c : g_clients) {
                FD_SET(c.sock, &read_set);
                if (c.sock > max_fd) max_fd = c.sock;
            }

            if (select(static_cast<int>(max_fd) + 1, &read_set, nullptr, nullptr, nullptr) < 0) {
                std::cerr << "select failed: " << net::error_text(net::last_error()) << "\n";
                break;
            }

            // new connection
            if (FD_ISSET(listener.get(), &read_set)) {
                sockaddr_storage peer{};
                sock_len peer_len = sizeof peer;
                socket_t s = accept(listener.get(), reinterpret_cast<sockaddr*>(&peer), &peer_len);
                if (s != INVALID_SOCK) {
                    if (static_cast<int>(g_clients.size()) >= MAX_CLIENTS) {
                        send_line(s, "Error: server full");
                        net::close_socket(s);
                    } else {
                        std::string name = next_default_name();
                        g_clients.push_back(Client{s, name, ""});
                        std::cout << net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len)
                                  << " connected as " << name << "\n";
                        send_line(s, "Welcome, you are " + name);
                        broadcast(name + " joined", s);
                    }
                }
            }

            // existing clients with data
            char buf[1024];
            for (auto& c : g_clients) {
                if (c.sock == INVALID_SOCK) continue;
                if (!FD_ISSET(c.sock, &read_set)) continue;
                long long n = net::recv_some(c.sock, buf, sizeof buf);
                if (n <= 0) {
                    net::close_socket(c.sock);
                    c.sock = INVALID_SOCK;
                    continue;
                }
                c.inbuf.append(buf, static_cast<size_t>(n));
                drain_lines(c);
            }

            // remove anyone closed this iteration, tell the others (R8)
            for (auto it = g_clients.begin(); it != g_clients.end();) {
                if (it->sock == INVALID_SOCK) {
                    std::cout << it->name << " disconnected\n";
                    std::string leaving = it->name;
                    it = g_clients.erase(it);
                    broadcast(leaving + " left");
                } else {
                    ++it;
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
