#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
ARTEFACTS_DIR="${1:-$ROOT_DIR/build/VLTSadalaras_artefacts/Release}"
DIST_DIR="$ROOT_DIR/dist"
STAGE_DIR="$ROOT_DIR/build/dmg_stage"
DMG_NAME="VLT-Sadalaras-macOS-Universal.dmg"

rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR" "$DIST_DIR"

echo "Staging macOS artefacts from: $ARTEFACTS_DIR"

cp -R "$ARTEFACTS_DIR/Standalone/VLT Sadalaras.app" "$STAGE_DIR/"
cp -R "$ARTEFACTS_DIR/VST3/VLT Sadalaras.vst3" "$STAGE_DIR/"
cp -R "$ARTEFACTS_DIR/AU/VLT Sadalaras.component" "$STAGE_DIR/"

cp -R "$ROOT_DIR/Samples" "$STAGE_DIR/"
cp -R "$ROOT_DIR/Assets" "$STAGE_DIR/"
cp -R "$ROOT_DIR/Presets" "$STAGE_DIR/"
cp "$ROOT_DIR/README.md" "$STAGE_DIR/"

cp "$ROOT_DIR/installer/macos/Install_Plugins_macOS.command" "$STAGE_DIR/"
chmod +x "$STAGE_DIR/Install_Plugins_macOS.command"
ln -s /Applications "$STAGE_DIR/Applications"

rm -f "$DIST_DIR/$DMG_NAME"
hdiutil create \
    -volname "VLT Sadalaras" \
    -srcfolder "$STAGE_DIR" \
    -ov \
    -format UDZO \
    "$DIST_DIR/$DMG_NAME"

echo "Created macOS installer DMG: $DIST_DIR/$DMG_NAME"
