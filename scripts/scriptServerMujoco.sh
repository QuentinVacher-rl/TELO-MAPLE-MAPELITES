#!/bin/bash
# Start the VcXsrv display server from WSL (only for Windows with WSL).
# Then run "export DISPLAY=:0" in your terminal: a script cannot do it for you.

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
CONFIG="$SCRIPT_DIR/config.xlaunch"

if ! command -v wslpath > /dev/null; then
    echo "Error: this script only works on WSL. On Linux, your existing display is used."
    exit 1
fi

if [ ! -f "$CONFIG" ]; then
    echo "Error: config.xlaunch not found in the script's directory."
    exit 1
fi

echo "Launching VcXsrv with config.xlaunch..."
cmd.exe /c "$(wslpath -w "$CONFIG")"

echo "X server launched. Now run: export DISPLAY=:0"
