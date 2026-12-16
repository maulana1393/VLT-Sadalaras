#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
APP_DEST="/Applications/VLT Sadalaras.app"
VST3_DEST="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DEST="$HOME/Library/Audio/Plug-Ins/Components"
LIB_DEST="$HOME/Documents/VLT Sadalaras"
LIB_FALLBACK="$HOME/Library/Application Support/VLT Sadalaras"

echo "========================================================"
echo "  VLT Sadalaras - Installer macOS 11+ (Intel & Apple Silicon)"
echo "========================================================"

mkdir -p "$VST3_DEST" "$AU_DEST" "$LIB_DEST" "$LIB_FALLBACK"

if [ -d "$SCRIPT_DIR/VLT Sadalaras.app" ]; then
    echo "[1/5] Memasang VLT Sadalaras.app ke /Applications..."
    rm -rf "$APP_DEST"
    cp -R "$SCRIPT_DIR/VLT Sadalaras.app" "$APP_DEST"
    xattr -cr "$APP_DEST" 2>/dev/null || true
    codesign --force --deep --sign - "$APP_DEST" 2>/dev/null || true
fi

if [ -d "$SCRIPT_DIR/VLT Sadalaras.vst3" ]; then
    echo "[2/5] Memasang VLT Sadalaras.vst3 ke $VST3_DEST..."
    rm -rf "$VST3_DEST/VLT Sadalaras.vst3"
    cp -R "$SCRIPT_DIR/VLT Sadalaras.vst3" "$VST3_DEST/"
    xattr -cr "$VST3_DEST/VLT Sadalaras.vst3" 2>/dev/null || true
    codesign --force --deep --sign - "$VST3_DEST/VLT Sadalaras.vst3" 2>/dev/null || true
fi

if [ -d "$SCRIPT_DIR/VLT Sadalaras.component" ]; then
    echo "[3/5] Memasang VLT Sadalaras.component (AU) ke $AU_DEST..."
    rm -rf "$AU_DEST/VLT Sadalaras.component"
    cp -R "$SCRIPT_DIR/VLT Sadalaras.component" "$AU_DEST/"
    xattr -cr "$AU_DEST/VLT Sadalaras.component" 2>/dev/null || true
    codesign --force --deep --sign - "$AU_DEST/VLT Sadalaras.component" 2>/dev/null || true
fi

echo "[4/5] Menyalin Samples, Assets, Presets, dan Sessions ke $LIB_DEST dan $LIB_FALLBACK..."
for folder in Samples Assets Presets Sessions; do
    if [ -d "$SCRIPT_DIR/$folder" ]; then
        cp -R "$SCRIPT_DIR/$folder" "$LIB_DEST/"
        cp -R "$SCRIPT_DIR/$folder" "$LIB_FALLBACK/"
    fi
done

echo "[5/5] Memperbarui cache Audio Unit (AU) macOS..."
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Selesai! VLT Sadalaras siap digunakan di macOS 11+ (Intel & Apple Silicon):"
echo "- Standalone : /Applications/VLT Sadalaras.app"
echo "- VST3       : $VST3_DEST/VLT Sadalaras.vst3"
echo "- AU         : $AU_DEST/VLT Sadalaras.component"
echo "- Library    : $LIB_DEST"
echo "- Cadangan   : $LIB_FALLBACK"
echo ""
read -p "Tekan Enter untuk membuka VLT Sadalaras sekarang..."
open "$APP_DEST" 2>/dev/null || true
