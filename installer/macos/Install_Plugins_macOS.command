#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
APP_DEST="/Applications/VLT Sadalaras.app"
VST3_DEST="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DEST="$HOME/Library/Audio/Plug-Ins/Components"
LIB_DEST="$HOME/Documents/VLT Sadalaras"

echo "=========================================="
echo "  VLT Sadalaras - Installer macOS"
echo "=========================================="

mkdir -p "$VST3_DEST" "$AU_DEST" "$LIB_DEST"

if [ -d "$SCRIPT_DIR/VLT Sadalaras.app" ]; then
    echo "[1/4] Memasang VLT Sadalaras.app ke /Applications..."
    rm -rf "$APP_DEST"
    cp -R "$SCRIPT_DIR/VLT Sadalaras.app" "$APP_DEST"
    xattr -dr com.apple.quarantine "$APP_DEST" 2>/dev/null || true
fi

if [ -d "$SCRIPT_DIR/VLT Sadalaras.vst3" ]; then
    echo "[2/4] Memasang VLT Sadalaras.vst3 ke $VST3_DEST..."
    rm -rf "$VST3_DEST/VLT Sadalaras.vst3"
    cp -R "$SCRIPT_DIR/VLT Sadalaras.vst3" "$VST3_DEST/"
    xattr -dr com.apple.quarantine "$VST3_DEST/VLT Sadalaras.vst3" 2>/dev/null || true
fi

if [ -d "$SCRIPT_DIR/VLT Sadalaras.component" ]; then
    echo "[3/4] Memasang VLT Sadalaras.component (AU) ke $AU_DEST..."
    rm -rf "$AU_DEST/VLT Sadalaras.component"
    cp -R "$SCRIPT_DIR/VLT Sadalaras.component" "$AU_DEST/"
    xattr -dr com.apple.quarantine "$AU_DEST/VLT Sadalaras.component" 2>/dev/null || true
fi

echo "[4/4] Menyalin Samples, Assets, Presets, dan Sessions ke $LIB_DEST..."
for folder in Samples Assets Presets Sessions; do
    if [ -d "$SCRIPT_DIR/$folder" ]; then
        cp -R "$SCRIPT_DIR/$folder" "$LIB_DEST/"
    fi
done

echo ""
echo "Selesai! VLT Sadalaras siap digunakan di macOS (Apple Silicon & Intel):"
echo "- Standalone : /Applications/VLT Sadalaras.app"
echo "- VST3       : $VST3_DEST/VLT Sadalaras.vst3"
echo "- AU         : $AU_DEST/VLT Sadalaras.component"
echo "- Library    : $LIB_DEST"
echo ""
read -p "Tekan Enter untuk menutup..."
