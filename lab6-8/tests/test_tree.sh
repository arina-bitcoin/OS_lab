#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$PROJECT_DIR"

FIFO="/tmp/manager_input_$$"
OUT="/tmp/manager_out_$$"
mkfifo "$FIFO"

./build/manager < "$FIFO" > "$OUT" 2>&1 &
MANAGER_PID=$!
exec 3>"$FIFO"

send() {
    echo "$1" >&3
    sleep 0.3
}

send "create 1"
send "create 2 1"
send "create 3 2"
sleep 0.5
send "exec 1 PING"
send "exec 2 PING"
send "exec 3 PING"
send "heartbit 500"

sleep 0.5
WORKER2_PID=$(grep -oE 'Ok: [0-9]+' "$OUT" | sed -n '2p' | awk '{print $2}')
echo "Killing worker 2 PID: $WORKER2_PID"
kill -9 "$WORKER2_PID" 2>/dev/null || true

sleep 4
send "exec 1 PING"
send "exec 3 PING"
send "exit"
exec 3>&-
wait $MANAGER_PID 2>/dev/null || true
cat "$OUT"
rm -f "$FIFO" "$OUT"
