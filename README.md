<div align="center">
  <img src="assets/header.svg" alt="Computer Networks Assignment 1: Socket Programming in C++17" width="100%" />
</div>

This repository contains the tutorial programs and assessed chat application for
Computer Networks Assignment 1. The programs demonstrate iterative, threaded,
and `select()`-based TCP servers in C++17. A shared header provides common
socket setup and Windows/POSIX compatibility.

## Assignment information

**Institute:** Institute of Space Technology

**Program:** Computer Science, 2025–2029

**Development environment:** Fedora KDE, GCC, C++17

| Group member | Registration number |
|---|---:|
| Fatima Asad | 250201007 |
| Hareem Ahad | 250201039 |
| Abduhoo Bin Nasir | 250201043 |
| M. Aamir Saifi | 250201069 |
| M. Abdullah Mehmood Khan Niazi | 250201107 |

## Repository contents

| Path | Description |
|---|---|
| [`code files/net.hpp`](code%20files/net.hpp) | Shared socket types, RAII ownership, connection helpers, transfer helpers, and message framing |
| `code files/daytime_*` | Daytime server and client from Tutorials 1–2 |
| `code files/echo_*` | Iterative echo server and interactive client from Tutorial 4 |
| [`code files/web_server.cpp`](code%20files/web_server.cpp) | Sequential static-file server with basic HTTP/1.0 responses from Tutorial 5 |
| `code files/frame_*` | Length-prefixed client and uppercase server from Tutorial 6 |
| [`code files/thread_server.cpp`](code%20files/thread_server.cpp) | One-thread-per-client echo server from Tutorial 8 |
| [`code files/select_server.cpp`](code%20files/select_server.cpp) | Single-threaded, `select()`-based echo server from Tutorial 9 |
| `code files/chat_*` | Multi-user chat server and client for the assessed assignment |
| [`www/`](www) | Sample files served by `web_server` |
| [`screenshots/`](screenshots) | Terminal evidence for the tutorial, chat, stress, and bonus runs |
| [`report.md`](report.md) | Written assignment report |
| [`bonus_crash/`](bonus_crash) | Optional web-server memory-exhaustion demonstration |

## Build

### CMake

Requirements: CMake 3.16 or later, a C++17 compiler, and a thread library.
From the repository root, run:

```bash
cmake -S "code files" -B build
cmake --build build
```

With a single-configuration generator, the executables are normally written to
`build/`. Visual Studio and other multi-configuration generators place them in
a configuration directory such as `build/Debug/`.

### Direct compilation on Linux

Compile an individual source file from `code files/`. For example:

```bash
cd "code files"
g++ -std=c++17 -Wall -Wextra -pthread chat_server.cpp -o chat_server
```

For a direct MinGW build on Windows, also link Winsock with `-lws2_32`. The
CMake configuration adds the Windows library automatically.

## Running the programs

The examples below assume a CMake build and that commands are run from the
repository root.

```bash
# Daytime service
./build/daytime_server 1313
./build/daytime_client 127.0.0.1 1313

# Iterative echo service
./build/echo_server 5000
./build/echo_client 127.0.0.1 5000

# Static web server; www is relative to the current directory
./build/web_server 8080 www
curl -i http://127.0.0.1:8080/

# Framed messages; each quoted argument is a separate message
./build/frame_server 5001
./build/frame_client 127.0.0.1 5001 "first message" "second message"

# Concurrent echo servers; echo_client works with either server
./build/thread_server 5000
./build/select_server 5000

# Multi-user chat
./build/chat_server 6000
./build/chat_client 127.0.0.1 6000
```

Start each server and its client in separate terminals. Most programs provide
the ports shown above as defaults. `frame_client` requires a host, port, and at
least one message.

On Windows, use the corresponding `.exe` path, for example
`build\Debug\chat_server.exe` for a Debug Visual Studio build.

## Architecture

<div align="center">
  <img src="assets/architecture.svg" alt="Application programs use the shared net.hpp layer, which supports Winsock and POSIX sockets" width="100%" />
</div>

[`net.hpp`](code%20files/net.hpp) centralizes platform conditionals and common
socket operations. Application sources still call standard socket functions
such as `accept()` and `select()`, but they do not contain platform-specific
`#ifdef` branches.

| Component | Responsibility |
|---|---|
| `net::Runtime` | Starts and stops Winsock on Windows; ignores `SIGPIPE` on POSIX |
| `net::Socket` | Move-only socket owner that closes its handle on destruction |
| `tcp_listen`, `tcp_connect` | Creates IPv4 TCP listeners and connections with `getaddrinfo()` |
| `send_all`, `recv_all` | Repeats transfers until a complete buffer is processed or an error occurs |
| `send_msg`, `recv_msg` | Sends a four-byte length prefix and a payload of at most 1 MiB |

## Part 1: Tutorial programs

| Tutorial | Program | Demonstrated concept |
|---|---|---|
| 1–2 | Daytime server and client | `socket`/`bind`/`listen`/`accept` lifecycle and server-initiated data |
| 4 | Echo server and client | Repeated byte transfer over one connection |
| 5 | Web server | Basic request parsing and static HTTP responses |
| 6 | Framed server and client | Four-byte network-order length prefix and payload handling |
| 8 | Thread server | Detached worker thread for each accepted client |
| 9 | Select server | Multiple echo clients handled by one event loop |

The Tutorial 9 server uses the existing `echo_client`; there is no separate
`select_client` executable.

## Part 2: Multi-user chat

<div align="center">
  <img src="assets/chat-select.svg" alt="The chat server uses one select loop, per-client input buffers, and command or broadcast handling" width="100%" />
</div>

The server is single-threaded. It rebuilds an `fd_set`, waits in `select()`, and
processes whichever listener or client sockets become readable. Every client
has an input buffer, allowing the server to reconstruct a line split across
multiple `recv()` calls and process several lines received together.

The client uses one thread for socket input while its main thread reads the
keyboard. Messages are newline-delimited.

### Commands

| Input | Result |
|---|---|
| `Hello everyone` | Broadcasts `Name: Hello everyone` to every other client |
| `/nick Anna` | Changes the name if it contains 1–16 letters, digits, or underscores and is unused |
| `/who` | Lists the currently connected names |
| `/quit` | Closes the client's connection |

### Requirement coverage

| Requirement | Implementation |
|---|---|
| R1 | `MAX_CLIENTS` limits the server to 60 stored clients |
| R2 | One server thread handles the listener and clients through `select()` |
| R3 | New connections receive sequential names such as `user1` |
| R4 | Ordinary text is broadcast with the sender's name |
| R5 | `/nick NAME` validates format and uniqueness |
| R6 | `/who` returns the connected-user list to the requester |
| R7 | `/quit` closes the requesting connection |
| R8 | Join, leave, and rename events are announced |
| R9 | Per-client buffers handle split and merged TCP input |
| R10 | A receiver thread displays incoming data while the main thread reads input |
| R11 | Platform-specific branches remain in `net.hpp`, not application `.cpp` files |

## Test evidence

The [`screenshots/`](screenshots) directory contains the submitted terminal
captures:

- `01`–`11`: tutorial servers and clients;
- `12`–`15`: a multi-client chat session, nickname changes, and server log;
- `16`–`18`: a line deliberately split across two sends for the R9 check;
- `19`–`20`: the optional web-server memory test.

## Part 3: Optional web-server memory test

[`bonus_crash/crash_webserver.sh`](bonus_crash/crash_webserver.sh) creates a
10 GiB sparse file and requests it from `web_server`. The server reads a file
into an `ostringstream` and then materializes a `std::string`, which can require
roughly two full in-memory representations. On the tested Linux environment,
this caused the process to be terminated under memory pressure.

This result depends on operating-system memory limits and overcommit behavior;
it is not guaranteed on every machine. The demonstration can exhaust system
memory, so it should only be run in an isolated environment with disposable
state, not on a shared workstation or server. It requires Bash, `truncate`, and
`curl`.

```bash
bash bonus_crash/crash_webserver.sh www 127.0.0.1 8080
rm -f www/huge.bin
```

## Known limitations

- The network helpers force IPv4 (`AF_INET`).
- Traffic is unencrypted and unauthenticated.
- Server sends are blocking; a client that stops reading can stall a server.
- The chat server is also constrained by the platform's `FD_SETSIZE` and file-descriptor limits.
- The web server processes one accepted connection at a time and loads the requested file into memory.
- The chat client's terminal output can interrupt a line currently being typed.

## Implementation note

The extracted assignment material did not include source listings for Tutorial
9 or the final chat sections. `select_server.cpp`, `chat_server.cpp`, and
`chat_client.cpp` were therefore implemented from the provided design and
requirements. The other tutorial programs were adapted to use the shared
`net.hpp` layer.
