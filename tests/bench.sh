#!/usr/bin/env bash
# Puts tests/bench under load on this machine, SECONDS_EACH (3) for each line. Load and server
# share the CPUs, so compare only runs on one machine, a few of them.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
server=
sockets=
trap 'kill $server $sockets 2>/dev/null || true; rm -rf "$work"' EXIT
ulimit -n "$(ulimit -Hn)"
seconds=${SECONDS_EACH:-3}

"${CC:-cc}" -O2 -pthread -D_GNU_SOURCE tests/bench/load.c -o "$work/load"
if [[ $# -gt 0 ]]; then program=$1; else program=$work/bench; blood build bench.main --release -o "$program"; fi
"$program" 2>/dev/null &
server=$!
for _ in $(seq 50); do curl -s -m 1 -o /dev/null http://127.0.0.1:3000/ && break; sleep 0.1; done
for connections in 1 64 512; do
    "$work/load" "text" "$connections" "$seconds" GET /
    "$work/load" "JSON" "$connections" "$seconds" POST /orders '{"id":1,"item":"tea","count":3}'
    "$work/load" "1,000 routes" "$connections" "$seconds" GET /routes/999/7
done
# The same with idle WebSockets beside it.
state() { echo "server: $(awk '/^VmRSS/ { print $2 " kB" } /^Threads/ { print $2 " threads" }' "/proc/$server/status" | paste -sd ' ')"; }
state
"$work/load" idle "${IDLE_SOCKETS:-5000}" &
sockets=$!
sleep 3
state
"$work/load" "text" 64 "$seconds" GET /
