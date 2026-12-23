#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
data="${XDG_DATA_HOME:-$HOME/.local/share}"
exe="$HOME/.local/bin/desktop-miku"
icon="$data/icons/hicolor/120x120/apps/desktop-miku.png"
entry="$data/applications/desktop-miku.desktop"
if [[ ${1:-} == --uninstall ]]; then
    rm -f "$exe" "$icon" "$entry" "$data/kglobalaccel/miku-toggle.desktop" "${XDG_CONFIG_HOME:-$HOME/.config}/autostart/desktop-miku.desktop"
    exit 0
fi
[[ -x build/desktop-miku && -s build/preview.png ]] || ./scripts/build.sh
sprites="$data/local/desktop-miku/sprites"
if [[ ! -e "$sprites" ]]; then
    mkdir -p "$sprites"
    cp assets/Miku/sprites/*.png "$sprites/"
fi
(cd build && QT_QPA_PLATFORM=offscreen ./desktop-miku --preview)
install -Dm755 build/desktop-miku "$exe"
install -Dm644 build/preview.png "$icon"
mkdir -p "$(dirname "$entry")"
cat > "$entry" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Desktop Miku
Comment=Play with a little desktop singer
Exec="$exe"
Icon=$icon
Terminal=false
StartupNotify=false
Categories=Game;Amusement;
DESKTOP
mkdir -p "$data/kglobalaccel"
cat > "$data/kglobalaccel/miku-toggle.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Show or hide Miku
Exec="$exe" --toggle
Icon=$icon
Terminal=false
StartupNotify=false
X-KDE-Shortcuts=Meta+Shift+M
DESKTOP
chmod u+x "$data/kglobalaccel/miku-toggle.desktop"
