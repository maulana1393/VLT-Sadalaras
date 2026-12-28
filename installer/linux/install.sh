#!/usr/bin/env bash
# Pasang VLT Sadalaras untuk pengguna ini saja (tanpa sudo).
set -euo pipefail

SRC="$(cd "$(dirname "$0")" && pwd)"
DOCS="$(xdg-user-dir DOCUMENTS 2>/dev/null || true)"
[[ -n "$DOCS" && "$DOCS" != "$HOME" ]] || DOCS="$HOME/Documents"
LIB="$DOCS/VLT Sadalaras"
APP="$HOME/.local/share/vlt-sadalaras"

mkdir -p "$LIB" "$APP" "$HOME/.local/share/applications" "$HOME/.lv2" "$HOME/.vst3"
cp -f "$SRC/VLT Sadalaras" "$APP/"
cp -a "$SRC/LV2/." "$HOME/.lv2/"
cp -a "$SRC/VST3/." "$HOME/.vst3/"

# Rekaman, preset, dan sesi milik pengguna yang sudah ada tidak ditimpa.
for d in Samples Assets Presets Sessions; do
    [[ -d "$SRC/$d" ]] || continue
    mkdir -p "$LIB/$d"
    cp -a --update=none "$SRC/$d/." "$LIB/$d/" 2>/dev/null || cp -an "$SRC/$d/." "$LIB/$d/"
done

cat > "$HOME/.local/share/applications/vlt-sadalaras.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=VLT Sadalaras
Exec="$APP/VLT Sadalaras"
Categories=AudioVideo;Audio;Music;
Terminal=false
DESKTOP

echo "Terpasang. Buka VLT Sadalaras dari menu aplikasi."
echo "Pustaka: $LIB"
