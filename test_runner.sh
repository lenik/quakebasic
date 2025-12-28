#!/bin/bash

# QuakeBasic Test Runner with Timeout Protection
# Usage: ./test_runner.sh <program.bas> [timeout_seconds]

PROGRAM="$1"
TIMEOUT="${2:-10}"  # Default 10 second timeout
QUAKEBASIC="./bin/quakebasic"

if [ ! -f "$PROGRAM" ]; then
    echo "Error: Test program '$PROGRAM' not found"
    exit 1
fi

if [ ! -x "$QUAKEBASIC" ]; then
    echo "Error: QuakeBasic executable not found or not executable"
    exit 1
fi

echo "Running QuakeBasic test: $PROGRAM (timeout: ${TIMEOUT}s)"
echo "================================================"

# Run with timeout protection
if command -v timeout >/dev/null 2>&1; then
    # Use GNU timeout if available
    timeout "$TIMEOUT" "$QUAKEBASIC" "$PROGRAM"
    EXIT_CODE=$?
elif command -v gtimeout >/dev/null 2>&1; then
    # Use gtimeout on macOS with coreutils
    gtimeout "$TIMEOUT" "$QUAKEBASIC" "$PROGRAM"
    EXIT_CODE=$?
else
    # Fallback: use bash built-in timeout simulation
    (
        "$QUAKEBASIC" "$PROGRAM" &
        PID=$!
        
        # Wait for timeout or completion
        for i in $(seq 1 "$TIMEOUT"); do
            if ! kill -0 "$PID" 2>/dev/null; then
                wait "$PID"
                exit $?
            fi
            sleep 1
        done
        
        # Timeout reached - kill the process
        echo "TIMEOUT: Test exceeded ${TIMEOUT} seconds"
        kill -TERM "$PID" 2>/dev/null
        sleep 1
        kill -KILL "$PID" 2>/dev/null
        exit 124
    )
    EXIT_CODE=$?
fi

echo "================================================"

case $EXIT_CODE in
    0)
        echo "✓ Test PASSED"
        ;;
    124)
        echo "✗ Test TIMEOUT (exceeded ${TIMEOUT}s)"
        ;;
    *)
        echo "✗ Test FAILED (exit code: $EXIT_CODE)"
        ;;
esac

exit $EXIT_CODE
