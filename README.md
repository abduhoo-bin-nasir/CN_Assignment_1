<div align="center">

<img src="assets/header.svg" alt="Computer Networks — Assignment 1 — Socket programming in C++17" width="100%" />

<br/>

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-build-064F8C?style=for-the-badge&logo=cmake&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-tested-FCC624?style=for-the-badge&logo=linux&logoColor=black)
![Windows](https://img.shields.io/badge/Windows-portable-0078D6?style=for-the-badge&logo=windows&logoColor=white)
![Protocol](https://img.shields.io/badge/TCP%2FIP-sockets-34d399?style=for-the-badge)

**A tour of TCP sockets in C++17** — from a one-line *daytime* server all the way to a
60-client, single-thread chat system, every program sharing one portable socket header.

</div>

<img src="assets/divider.svg" alt="" width="100%" />

## 👥 Group members

> **Institute of Space Technology** — Computer Science, 2024–2028 · built and test-run on Fedora KDE (g++, C++17)

| Name | Registration No. |
|---|---|
| Fatima Asad | 250201007 |
| Hareem Ahad | 250201039 |
| Abduhoo Bin Nasir | 250201043 |
| M. Aamir Saifi | 250201069 |
| M. Abdullah Mehmood Khan Niazi | 250201107 |

<img src="assets/divider.svg" alt="" width="100%" />

## 🏗️ Architecture

Every program `#include`s a single header, [`net.hpp`](code%20files/net.hpp). It isolates all
operating-system differences — Winsock on Windows, BSD sockets on Linux/macOS — behind an
RAII socket API, so **no application file contains a single `#ifdef`** (requirement R11).

<div align="center">
<img src="assets/architecture.svg" alt="Layered architecture: the tutorial programs and the chat app sit on top of net.hpp, which wraps Winsock on Windows and BSD sockets on Linux/macOS" width="100%" />
</div>

What `net.hpp` gives every program:

| Primitive | Purpose |
|---|---|
| `net::Runtime` | RAII start/stop (`WSAStartup` on Windows, ignores `SIGPIPE` on POSIX) |
| `net::Socket` | Move-only RAII handle — closes itself, never double-closes |
| `tcp_listen` / `tcp_connect` | `getaddrinfo`-based setup of a listening or connected socket |
| `send_all` / `recv_all` | Loop until the whole buffer is sent/received (handles short reads) |
| `send_msg` / `recv_msg` | 4-byte length prefix + payload framing (1 MiB cap) |

<img src="assets/divider.svg" alt="" width="100%" />

## 📂 Contents

| File | What it is |
|---|---|
| `code files/net.hpp` | Portable socket layer (Tutorial 3) — used by every program below |
| `code files/daytime_server.cpp` · `daytime_client.cpp` | Tutorial 1–2 — `socket`/`bind`/`listen`/`accept`, sends date/time |
| `code files/echo_server.cpp` · `echo_client.cpp` | Tutorial 4 — one recv/send loop per connection |
| `code files/web_server.cpp` + `www/` | Tutorial 5 — static files over HTTP/1.0 |
| `code files/frame_server.cpp` · `frame_client.cpp` | Tutorial 6 — length-prefixed messages, upper-cases text |
| `code files/thread_server.cpp` | Tutorial 8 — one `std::thread` per client |
| `code files/select_server.cpp` | Tutorial 9 — one thread, `select()`, many clients |
| `code files/chat_server.cpp` · `chat_client.cpp` | **Assignment** — multi-user chat system (R1–R11) |
| `bonus_crash/crash_webserver.sh` | Bonus — crashes `web_server` with a single HTTP request |
| `code files/CMakeLists.txt` | Builds everything in one step |

<img src="assets/divider.svg" alt="" width="100%" />

## 💬 Part 2 — Multi-user chat system

`chat_server.cpp` runs **one thread** with a single `select()` loop over the listener and every
connected client socket, serving up to **60 clients**. Each client has a per-socket input buffer,
so a line split across two `recv()` calls — or several lines arriving in one — is still parsed
correctly. `chat_client.cpp` runs two threads: one reads the keyboard and sends, the other receives
and prints, so incoming messages appear even while you type (R10).

<div align="center">
<img src="assets/chat-select.svg" alt="The chat server's single select() loop receives a line from one client and broadcasts it to all the others" width="100%" />
</div>

<details>
<summary><b>Requirements R1–R11 — how each is met</b></summary>

<br/>

| Requirement | How it's met |
|---|---|
| **R1** — up to 60 clients | `MAX_CLIENTS = 60`; the server politely refuses and closes any connection past that |
| **R2** — one thread + `select()` | Single `select()` loop over listener + client sockets, no threads |
| **R3** — default name `userN` | Assigned on connect, skipping any name already in use |
| **R4** — chat text broadcast with sender name | `Name: message` sent to every other client |
| **R5** — `/nick NAME` | 1–16 letters/digits/`_`, rejected if already taken |
| **R6** — `/who` | Lists all connected names |
| **R7** — `/quit` | Closes that client's connection |
| **R8** — join/leave announcements | `Name joined` / `Name left` broadcast to the others |
| **R9** — partial/merged lines handled | Per-client buffer accumulates bytes, processes only complete lines |
| **R10** — client shows text while typing | Client uses two threads — keyboard sender + socket receiver |
| **R11** — `net.hpp` only, no `#ifdef` in app code | All platform differences isolated in `net.hpp` |

</details>

#### Chat protocol quick reference

| Client sends | Meaning |
|---|---|
| `Hello everybody` | chat text, broadcast to everyone else |
| `/nick Anna` | change name (1–16 letters/digits/`_`, must be unique) |
| `/who` | list connected names |
| `/quit` | disconnect |

> **Server → client messages:** `Name: text` · `Name joined` · `Name left` · `OldName is now NewName` · `Users: ...` · `Error: ...`

<img src="assets/divider.svg" alt="" width="100%" />

## 🔨 Build

**One program at a time** (from inside `code files/`):

```bash
g++ -std=c++17 -Wall -Wextra -pthread -o <name> <name>.cpp
```

**Everything at once** (CMake, from the repo root):

```bash
cmake -S "code files" -B build && cmake --build build
```

<img src="assets/divider.svg" alt="" width="100%" />

## ▶️ Run

```bash
# Tutorial 5 — static web server (serves ./www over HTTP/1.0 on :8080)
./web_server 8080 www
curl -i http://localhost:8080/

# Tutorial 9 — one-thread, many-client echo server
./select_server 5000

# Assignment — multi-user chat
./chat_server 6000                 # terminal 1: the server
./chat_client 127.0.0.1 6000       # terminals 2..N: each client
```

<img src="assets/divider.svg" alt="" width="100%" />

## 💥 Part 3 — Bonus: crashing the web server

`bonus_crash/crash_webserver.sh` exploits a limit the manual itself names: `read_file()` in
`web_server.cpp` copies an entire requested file into memory **twice** (an `ostringstream`
buffer, then a `std::string`) before sending it.

The script `truncate`s a **10 GB sparse file** and requests it over HTTP. The server's memory
climbs into the gigabytes within seconds, and the Linux OOM-killer terminates the process —
taking down every other connected client too, from a single request.

```bash
./bonus_crash/crash_webserver.sh www 127.0.0.1 8080
# then clean up:  rm -f www/huge.bin
```

<img src="assets/divider.svg" alt="" width="100%" />

## 🖼️ Screenshots

All test-run evidence lives in [`screenshots/`](screenshots) — the tutorial servers/clients
(Part 1), the three-client chat session with `/nick` renames and a rejected duplicate (Part 2),
the R9 split-line stress test, and the bonus crash showing the server's terminal print `Killed`.

<img src="assets/divider.svg" alt="" width="100%" />

## ⚠️ Known limitations

- The chat and iterative servers use blocking `send()`; a client that never reads its socket could stall the server.
- No encryption or authentication anywhere (plaintext TCP).
- IPv4 only.
- The web server is single-connection-at-a-time and loads whole files into memory (see the bonus above).

<br/>

> **A note on two files.** The assignment PDF's Tutorial 9 and Sections 11.4/11.5 ("copy the code
> below") contained no code in the extracted text, so `select_server.cpp` and
> `chat_server.cpp`/`chat_client.cpp` are written from the stated design (Section 11.3) and
> requirements (R1–R11). Everything else is the manual's own code, rebuilt on `net.hpp` and
> compiled clean with `-Wall -Wextra`.

<div align="center">
<br/>
<img src="assets/divider.svg" alt="" width="100%" />
<sub>Computer Networks · Assignment 1 · Institute of Space Technology</sub>
</div>
