#!/usr/bin/env bash
# Launch droneui with a clean environment to avoid snap/GLIBC conflicts.
set -euo pipefail

# Keep display variables from current shell
DISPLAY_VAL=${DISPLAY:-:0}
XAUTH_VAL=${XAUTHORITY:-/run/user/$(id -u)/gdm/Xauthority}
RUNTIME_VAL=${XDG_RUNTIME_DIR:-/run/user/$(id -u)}

# Ensure HOME is set for Qt/gtk paths
HOME_VAL=${HOME:-/home/$(id -un)}

# System library paths only
SYS_LD="/lib/x86_64-linux-gnu:/usr/lib/x86_64-linux-gnu"

cd "$(dirname "$0")/build"
exec env -i \
    DISPLAY="$DISPLAY_VAL" \
    XAUTHORITY="$XAUTH_VAL" \
    XDG_RUNTIME_DIR="$RUNTIME_VAL" \
    HOME="$HOME_VAL" \
    PATH="/usr/bin:/bin:/usr/local/bin" \
    LD_LIBRARY_PATH="$SYS_LD" \
    QT_QPA_PLATFORM=xcb \
    QT_QPA_PLATFORMTHEME= \
    QT_STYLE_OVERRIDE=fusion \
    QT_NO_ACCESSIBILITY=1 \
    LIBGL_ALWAYS_SOFTWARE=1 \
    ./droneui
