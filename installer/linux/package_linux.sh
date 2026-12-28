#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
ARTEFACTS_DIR="${1:-$ROOT_DIR/build/VLTSadalaras_artefacts/Release}"
DIST_DIR="$ROOT_DIR/dist"
STAGE_DIR="$ROOT_DIR/build/linux_package_stage"
PACKAGE_NAME="VLT-Sadalaras-Linux-x86_64"
PACKAGE_DIR="$STAGE_DIR/$PACKAGE_NAME"
ARCHIVE="$DIST_DIR/$PACKAGE_NAME.tar.gz"

rm -rf "$STAGE_DIR"
mkdir -p "$PACKAGE_DIR" "$DIST_DIR"

cp -a "$ARTEFACTS_DIR/Standalone/VLT Sadalaras" "$PACKAGE_DIR/"

if [[ -d "$ARTEFACTS_DIR/LV2" ]]; then
    cp -a "$ARTEFACTS_DIR/LV2" "$PACKAGE_DIR/"
fi

if [[ -d "$ARTEFACTS_DIR/VST3" ]]; then
    cp -a "$ARTEFACTS_DIR/VST3" "$PACKAGE_DIR/"
fi

for directory in Samples Assets Presets Sessions; do
    if [[ -d "$ROOT_DIR/$directory" ]]; then
        cp -a "$ROOT_DIR/$directory" "$PACKAGE_DIR/"
    fi
done

cp "$ROOT_DIR/installer/linux/install.sh" "$PACKAGE_DIR/"
chmod +x "$PACKAGE_DIR/install.sh"
cp "$ROOT_DIR/README.md" "$PACKAGE_DIR/"
cp "$ROOT_DIR/For Linux/README_LINUX.txt" "$PACKAGE_DIR/"
cp "$ROOT_DIR/PANDUAN.md" "$PACKAGE_DIR/"
cp "$ROOT_DIR/docs/FORMAT-VLTALAT-v2.md" "$PACKAGE_DIR/"

rm -f "$ARCHIVE"
tar -czf "$ARCHIVE" -C "$STAGE_DIR" "$PACKAGE_NAME"
sha256sum "$ARCHIVE" | sed "s#  $DIST_DIR/#  #" > "$ARCHIVE.sha256"

echo "Created Linux package: $ARCHIVE"
echo "Created checksum: $ARCHIVE.sha256"
