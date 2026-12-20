#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
g++ -std=c++11 test_team.cpp -o "$tmp/test-team"
g++ -std=c++11 battleship.cpp -lsqlite3 -o "$tmp/server"
cd "$tmp"
./server >log 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true' EXIT
sleep 0.4
kill -0 "$pid" || { cat log; exit 1; }
timeout 20 ./test-team
