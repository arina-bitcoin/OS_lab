#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$PROJECT_DIR"

echo "Building project..."
cmake -S . -B build >/dev/null
cmake --build build >/dev/null

echo ""
echo "=== Test: basic operations and heartbeat ==="
"$SCRIPT_DIR/test_basic.sh"

echo ""
echo "=== Test: kill worker and continue ==="
"$SCRIPT_DIR/test_kill.sh"

echo ""
echo "=== Test: tree structure and kill middle node ==="
"$SCRIPT_DIR/test_tree.sh"

echo ""
echo "=== Test: error handling ==="
"$SCRIPT_DIR/test_errors.sh"

echo ""
echo "All tests completed."
