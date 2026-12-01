#!/bin/bash
# Launcher wrapper for projectM-pipewire

# Get the directory where this script is located
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECTM_BIN="${SCRIPT_DIR}/projectM-pipewire"

# Prefer Wayland if available, fallback to X11/XWayland
if [ -z "$QT_QPA_PLATFORM" ]; then
    export QT_QPA_PLATFORM="wayland;xcb"
fi

exec "$PROJECTM_BIN" "$@"
