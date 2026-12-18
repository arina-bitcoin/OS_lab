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
    sleep 0.2
}

send "create 1"
send "create 1"
send "create 2 99"
send "create -3"
send "exec 99 PING"
send "remove 99"
send "heartbit -100"
send "heartbit 0"
send "unknown_command"
send "remove 1"
send "exit"
exec 3>&-
wait $MANAGER_PID 2>/dev/null || true
rm -f "$FIFO"
