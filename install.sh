#!/bin/bash
# kdear installer — builds the QML plugin (Bluetooth backend) and installs the
# Plasma widget. User-local install; no root needed.
set -e

HERE="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$HERE/build"

# ── 1. Build + install the QML plugin (com.kdear / KdearState) ──────────────
cmake -B "$BUILD_DIR" -S "$HERE" -DINSTALL_USER=ON
cmake --build "$BUILD_DIR"
cmake --install "$BUILD_DIR"

# ── 2. Install the Plasma widget ────────────────────────────────────────────
# kpackagetool6 registers it so Plasma's "Add Widgets" can find it.
if kpackagetool6 --type Plasma/Applet --list 2>/dev/null | grep -q '^com.github.kdear$'; then
    kpackagetool6 --type Plasma/Applet --upgrade "$HERE/plasmoid"
else
    kpackagetool6 --type Plasma/Applet --install "$HERE/plasmoid"
fi

echo
echo "Done."
echo "  • Add the widget: right-click your panel/tray -> Add Widgets -> search 'kdear',"
echo "    or add it to the System Tray via its settings."
echo
echo "If the widget doesn't appear yet, reload Plasma:"
echo "    kquitapp6 plasmashell && kstart plasmashell"
