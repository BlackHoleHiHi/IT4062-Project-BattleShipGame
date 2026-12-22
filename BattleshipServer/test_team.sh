#!/bin/sh
set -eu
cd "$(dirname "$0")"
make battleship
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for mode in duel team; do
    g++ -std=c++11 "test_$mode.cpp" -o "$tmp/test"
    mkdir "$tmp/$mode"
    cp battleship "$tmp/$mode/server"
    (
        cd "$tmp/$mode"
        ./server >log 2>&1 &
        pid=$!
        trap 'kill "$pid" 2>/dev/null || true' EXIT
        sleep 0.4
        kill -0 "$pid" || { cat log; exit 1; }
        timeout 25 ../test
    )
done
