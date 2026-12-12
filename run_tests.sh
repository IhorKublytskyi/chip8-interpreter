#!/usr/bin/env bash
# Runs every CHIP-8 test ROM one by one.
# Close the emulator window to move on to the next test.

set -u

EMULATOR="./main"
TESTS_DIR="${1:-tests}"

if [[ ! -x "$EMULATOR" ]]; then
    echo "Emulator not found at $EMULATOR. Build it first: make debug" >&2
    exit 1
fi

shopt -s nullglob
roms=("$TESTS_DIR"/*.ch8)

if (( ${#roms[@]} == 0 )); then
    echo "No .ch8 files found in $TESTS_DIR" >&2
    exit 1
fi

for rom in "${roms[@]}"; do
    echo "Running $(basename "$rom") — close the window to continue"
    "$EMULATOR" "$rom" || echo "  exited with code $?" >&2
done

echo "All tests finished."
