#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$PROJECT_DIR"

FIFO="/tmp/manager_input_$$"
mkfifo "$FIFO"

./build/manager < "$FIFO" &
MANAGER_PID=$!
exec 3>"$FIFO"

send() {
    echo "$1" >&3
    sleep 0.3
}

send "create 1"
send "exec 1 PING"
send "heartbit 500"
sleep 5
send "exit"
exec 3>&-
wait $MANAGER_PID 2>/dev/null || true
rm -f "$FIFO"
