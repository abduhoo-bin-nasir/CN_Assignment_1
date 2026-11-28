#Abduhoo, Aamir, Hareem, Faima, Abdullah
#PRESENT: 

#!/bin/bash
# Bonus: crashes web_server.cpp (the C++ web server from Tutorial 5) with
# a single HTTP request, by exploiting the limit the manual itself names
# in Section 7.10: "It reads each whole file into memory. It is not good
# for very large files."
#
# read_file() in web_server.cpp does:
#     std::ostringstream buffer;
#     buffer << in.rdbuf();      // copy #1: whole file into the stream
#     out = buffer.str();        // copy #2: whole file into a std::string
# For a file bigger than RAM, those allocations exhaust memory and the
# kernel OOM-killer kills the server process -- taking down every other
# connected client with it, not just this request.
#
# Usage: ./crash_webserver.sh [www-folder] [host] [port]

WWW="${1:-www}"
HOST="${2:-127.0.0.1}"
PORT="${3:-8080}"
BIGFILE="$WWW/huge.bin"

echo "Creating a 10 GB sparse file at $BIGFILE (uses ~0 bytes of real disk)..."
truncate -s 10G "$BIGFILE"
ls -lh "$BIGFILE"

echo
echo "Requesting it from the server at http://$HOST:$PORT/huge.bin ..."
echo "(watch the server's own terminal / 'top' -- its memory will climb"
echo " until the OS kills it)"
curl -s -o /dev/null -w "HTTP status: %{http_code}\n" "http://$HOST:$PORT/huge.bin"

echo
echo "If the server crashed, the line above will show status 000"
echo "(connection reset) and the server's terminal will show 'Killed'."
echo
echo "Clean up with: rm -f '$BIGFILE'"
