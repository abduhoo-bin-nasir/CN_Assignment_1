// select_server.cpp - Tutorial 9: one thread, many clients, via select()
//
// NOTE: the source PDF's Tutorial 9 section (code body) did not extract
// from the manual, so this follows the pattern used by the manual's own
// web server timeout code and the chat server design in Section 11.3:
// one fd_set holding the listener + every client socket, select() to find
// which are ready, accept() for the listener, recv()/send() for clients.
#include <algorithm>
#include <iostream>
#include <vector>
#include "net.hpp"

int main(int argc, char** argv) {
  const char* port = (argc > 1) ? argv[1] : "5000";
  try {
    net::Runtime runtime;
    net::Socket listener = net::tcp_listen(port);
    std::cout << "Select-based echo server on port " << port << "\n";

    std::vector<socket_t> clients;

    for (;;) {
      fd_set read_set;
      FD_ZERO(&read_set);
      FD_SET(listener.get(), &read_set);
      socket_t max_fd = listener.get();

      for (socket_t c : clients) {
        FD_SET(c, &read_set);
        if (c > max_fd) max_fd = c;
      }

      int ready = select(static_cast<int>(max_fd) + 1, &read_set, nullptr, nullptr, nullptr);
      if (ready < 0) {
        std::cerr << "select failed: " << net::error_text(net::last_error()) << "\n";
        break;
      }

      // New connection?
      if (FD_ISSET(listener.get(), &read_set)) {
        sockaddr_storage peer{};
        sock_len peer_len = sizeof peer;
        socket_t client = accept(listener.get(),
                                  reinterpret_cast<sockaddr*>(&peer), &peer_len);
        if (client != INVALID_SOCK) {
          clients.push_back(client);
          std::cout << "Client " << net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len)
                     << " connected (" << clients.size() << " active)\n";
        }
      }

      // Existing clients with data (or a close)
      std::vector<socket_t> to_remove;
      char buf[1024];
      for (socket_t c : clients) {
        if (!FD_ISSET(c, &read_set)) continue;
        long long n = net::recv_some(c, buf, sizeof buf);
        if (n <= 0 || !net::send_all(c, buf, static_cast<size_t>(n))) {
          net::close_socket(c);
          to_remove.push_back(c);
        }
      }
      for (socket_t c : to_remove) {
        clients.erase(std::remove(clients.begin(), clients.end(), c), clients.end());
        std::cout << "Client disconnected (" << clients.size() << " active)\n";
      }
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
}
