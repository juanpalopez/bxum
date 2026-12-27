#!/usr/bin/env bash
# Crashes, stops and orphans the workers of examples/processes, given as a built program.
set -euo pipefail
program=$1
url=http://127.0.0.1:3000
parent=

fail() { echo "FAIL: $1" >&2; exit 1; }
cleanup() { [[ -z $parent ]] || kill -9 "$parent" 2>/dev/null || true; }
trap cleanup EXIT

pids() { for _ in $(seq 60); do curl -s -m 2 "$url/pid" || true; echo; done | sed '/^$/d' | sort -u; }
start() {
    "$program" 2>/dev/null &
    parent=$!
    for _ in $(seq 50); do curl -s -m 1 -o /dev/null "$url/pid" && return; sleep 0.1; done
    fail "the server did not start"
}
# Waits until nothing listens any more.
gone() { for _ in $(seq 50); do curl -s -m 1 -o /dev/null "$url/pid" || return 0; sleep 0.1; done; fail "$1"; }

start
before=$(pids)
[[ $(curl -s "$url/items/0") == tea ]] || fail "no answer"
for _ in 1 2 3; do
    if curl -s -m 2 -o /dev/null "$url/items/9"; then fail "the crash was answered"; fi
    [[ $(curl -s -m 2 --retry 5 --retry-all-errors --retry-delay 0 "$url/items/1") == bread ]] || fail "no answer after a crash"
done
sleep 0.5
after=$(pids)
[[ $(wc -l <<<"$after") -ge 2 ]] || fail "crashed workers were not replaced"
[[ $before != "$after" ]] || fail "no worker crashed"

kill -TERM "$parent"
wait "$parent" || fail "SIGTERM: exit $?"
gone "workers outlived SIGTERM"

start
kill -9 "$parent"
wait "$parent" 2>/dev/null || true
gone "workers outlived their parent"
parent=
echo "ok: workers restart, stop and do not outlive their parent"
