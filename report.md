# Assignment 1 — Computer Networks
**Institute of Space Technology — Computer Science, 2024–2028**

**Group members:**
| Name | Registration No. |
|---|---|
| Fatima Asad | 250201007 |
| Hareem Ahad | 250201039 |
| Abduhoo Bin Nasir | 250201043 |
| M. Aamir Saifi | 250201069 |
| M. Abdullah Mehmood Khan Niazi | 250201107 |

Built and tested on Fedora KDE (g++, C++17). All programs use the portable
socket layer `net.hpp` from Tutorial 3.

## Part 1 — Running the example servers/clients (4 marks)

| # | Program | What it shows | Screenshot |
|---|---|---|---|
| 1 | Daytime server + client | `socket`/`bind`/`listen`/`accept` cycle; server sends the date/time and closes | `screenshots/01_tutorial1_daytime_server.jpg`, `screenshots/02_tutorial2_daytime_client.jpg` |
| 2 | Echo server + client | One recv/send loop per connection | `screenshots/03_tutorial4_echo_server.jpg`, `screenshots/04_tutorial4_echo_client.jpg` |
| 3 | Web server | Serves static files over HTTP/1.0 from `www/`, tested with `curl -i` | `screenshots/05_tutorial5_web_server.jpg`, `screenshots/06_tutorial5_web_client_curl.jpg` |
| 4 | Framed server + client | Length-prefixed messages (4-byte header + payload), converts text to upper case | `screenshots/07_tutorial6_frame_server.jpg`, `screenshots/08_tutorial6_frame_client.jpg` |
| 5 | Threaded server | One `std::thread` per client, serves two clients at once | `screenshots/09_tutorial8_thread_server.jpg` |
| 6 | Select-based server | One thread, `select()` multiplexes many clients | `screenshots/10_tutorial9_select_server.jpg`, `screenshots/11_tutorial9_select_client.jpg` |

## Part 2 — Multi-user chat system (5 marks)

`chat_server.cpp` / `chat_client.cpp`. Single-threaded server using `select()`
over the listener and every connected client socket, so it can serve up to 60
clients from one thread. Each client gets a per-socket input buffer so a line
split across two `recv()` calls (or several lines arriving in one call) is
still parsed correctly.

| Requirement | How it's met |
|---|---|
| R1 — up to 60 clients | `MAX_CLIENTS = 60`; server politely refuses and closes any connection past that |
| R2 — one thread + select() | Single `select()` loop over listener + client sockets, no threads |
| R3 — default name userN | Assigned on connect, skipping any name already in use |
| R4 — chat text broadcasts with sender name | `Name: message` sent to every other client |
| R5 — `/nick NAME` | 1–16 letters/digits/`_`, rejected if already taken |
| R6 — `/who` | Lists all connected names |
| R7 — `/quit` | Closes that client's connection |
| R8 — join/leave announcements | `Name joined` / `Name left` broadcast to the others |
| R9 — partial/merged lines handled correctly | Per-client buffer accumulates bytes and only processes complete lines |
| R10 — client shows incoming text while typing | Client runs two threads: one reads the keyboard and sends, a second receives and prints |
| R11 — `net.hpp` only, no `#ifdef` in application code | Confirmed — all platform differences are isolated in `net.hpp` |

**Test run:** three clients connected (`Anna`, `Niazi`, `Fatima`/`Hareem` in
sequence), renamed with `/nick`, chatted, one duplicate name was correctly
rejected (`/nick Fatima&Hareem` — invalid characters — then `/nick Fatima` —
accepted), and disconnects were announced to the others.
Screenshots: `screenshots/12_assignment_chat_anna.jpg`, `screenshots/13_assignment_chat_niazi.jpg`,
`screenshots/14_assignment_chat_fatima_hareem.jpg`, `screenshots/15_assignment_chat_server_log.jpg`.

**R9 stress test** (the manual's own test, Section 11.6): one line sent as
`"Hel"`, then a 2-second pause, then `"lo\n"` — split across two TCP
segments. The listening client still received it as a single `user2: Hello`
line, confirming the per-client input buffer reassembles partial data
correctly. Screenshots: `screenshots/16_assignment_chat_split_line_listener.jpg` (the
client that received the message), `screenshots/17_assignment_chat_split_line_sender.jpg`
(the one sending the split data), `screenshots/18_assignment_chat_split_line_server.jpg`
(server log for that session).

## Part 3 — Bonus: crashing the web server

`bonus_crash/crash_webserver.sh` exploits a limit the web server actually has:
`read_file()` in `web_server.cpp` copies an entire requested file into memory
twice (`ostringstream` buffer, then a `std::string` copy) before sending it.

The script creates a 10 GB sparse file and requests it over HTTP. The server's
memory use climbs into the gigabytes within seconds, and the Linux
out-of-memory killer kills the process — from a single HTTP request, taking
down the server for every other connected client too, not just this one.

Screenshots: `screenshots/19_bonus_crash_script.jpg` (the attack script's own
output) and `screenshots/20_bonus_crash_server.jpg` (the web server's terminal,
showing `Killed` — the OS terminated it).

## Known limitations

- The chat and iterative servers use blocking `send()`; a client that never
  reads its socket could stall the server.
- No encryption or authentication anywhere (plaintext TCP).
- IPv4 only.
- The web server is single-connection-at-a-time and loads whole files into
  memory (see the bonus above).
