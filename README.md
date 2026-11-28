# Computer Networks — Assignment 1

Built and test-run on Fedora/Linux with g++ (C++17).

## Group members

| Name | Registration No. |
|---|---|
| Fatima Asad | 250201007 |
| Hareem Ahad | 250201039 |
| Abduhoo Bin Nasir | 250201043 |
| M. Aamir Saifi | 250201069 |
| M. Abdullah Mehmood Khan Niazi | 250201107 |

## Contents

| File | What it is |
|---|---|
| `code files/net.hpp` | Portable socket layer (Tutorial 3) — used by every program below |
| `code files/daytime_server.cpp` / `daytime_client.cpp` | Tutorial 1–2 |
| `code files/echo_server.cpp` / `echo_client.cpp` | Tutorial 4 |
| `code files/web_server.cpp` + `www/` | Tutorial 5 |
| `code files/frame_server.cpp` / `frame_client.cpp` | Tutorial 6 |
| `code files/thread_server.cpp` | Tutorial 8 (one thread per client) |
| `code files/select_server.cpp` | Tutorial 9 (one thread, `select()`, many clients) |
| `code files/chat_server.cpp` / `chat_client.cpp` | **Assignment**: the multi-user chat system (R1–R11) |
| `bonus_crash/crash_webserver.sh` | Bonus: crashes `web_server` with one HTTP request |
| `code files/CMakeLists.txt` | Builds everything in one step |

## Note on two files

The assignment PDF's Section 10 ("Tutorial 9 — `select()`") and Sections
11.4/11.5 ("copy the code below") did not actually contain any code in
the extracted text — those pages/snippets didn't come through. So
`select_server.cpp` and `chat_server.cpp`/`chat_client.cpp` are written
from the stated design (Section 11.3) and requirements (R1–R11), not
copied from the manual. Everything else is the manual's own code,
rebuilt with `net.hpp` and compiled clean with `-Wall -Wextra`.

## Build

From inside `code files/`:

```
g++ -std=c++17 -Wall -Wextra -pthread -o <name> <name>.cpp
```

or just:

```
cmake -S "code files" -B build && cmake --build build
```

## Chat protocol quick reference

| Client sends | Meaning |
|---|---|
| `Hello everybody` | chat text, broadcast to everyone else |
| `/nick Anna` | change name (1–16 letters/digits/`_`, must be unique) |
| `/who` | list connected names |
| `/quit` | disconnect |

Server→client messages: `Name: text`, `Name joined`, `Name left`,
`OldName is now NewName`, `Users: ...`, `Error: ...`.
