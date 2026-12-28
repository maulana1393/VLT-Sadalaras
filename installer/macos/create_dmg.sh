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

# Embed Samples, Assets, and Presets inside Standalone .app/Contents/Resources
# so macOS users can drag VLT Sadalaras.app directly to /Applications and play immediately.
APP_RES="$STAGE_DIR/VLT Sadalaras.app/Contents/Resources"
mkdir -p "$APP_RES"
cp -R "$ROOT_DIR/Samples" "$APP_RES/"
cp -R "$ROOT_DIR/Assets" "$APP_RES/"
cp -R "$ROOT_DIR/Presets" "$APP_RES/"
cp -R "$ROOT_DIR/Sessions" "$APP_RES/"

# Also include top-level Samples/Assets/Presets/Sessions for VST3 & AU via Install_Plugins_macOS.command
cp -R "$ROOT_DIR/Samples" "$STAGE_DIR/"
cp -R "$ROOT_DIR/Assets" "$STAGE_DIR/"
cp -R "$ROOT_DIR/Presets" "$STAGE_DIR/"
cp -R "$ROOT_DIR/Sessions" "$STAGE_DIR/"
cp "$ROOT_DIR/README.md" "$STAGE_DIR/"
if [ -f "$ROOT_DIR/PANDUAN.md" ]; then
    cp "$ROOT_DIR/PANDUAN.md" "$STAGE_DIR/"
fi
if [ -f "$ROOT_DIR/For Mac Os/README_MACOS.txt" ]; then
    cp "$ROOT_DIR/For Mac Os/README_MACOS.txt" "$STAGE_DIR/"
fi
cp "$ROOT_DIR/docs/FORMAT-VLTALAT-v2.md" "$STAGE_DIR/"

cp "$ROOT_DIR/installer/macos/Install_Plugins_macOS.command" "$STAGE_DIR/"
chmod +x "$STAGE_DIR/Install_Plugins_macOS.command"
ln -s /Applications "$STAGE_DIR/Applications"

# Tanam pustaka juga di dalam bundle VST3 & AU agar plugin langsung siap pakai di DAW
# meskipun plugin disalin manual tanpa menjalankan Install_Plugins_macOS.command.
for PLUGIN_BUNDLE in "$STAGE_DIR/VLT Sadalaras.vst3" "$STAGE_DIR/VLT Sadalaras.component"; do
    if [ -d "$PLUGIN_BUNDLE" ]; then
        PLUGIN_RES="$PLUGIN_BUNDLE/Contents/Resources"
        mkdir -p "$PLUGIN_RES"
        cp -R "$ROOT_DIR/Samples" "$PLUGIN_RES/"
        cp -R "$ROOT_DIR/Assets" "$PLUGIN_RES/"
        cp -R "$ROOT_DIR/Presets" "$PLUGIN_RES/"
        cp -R "$ROOT_DIR/Sessions" "$PLUGIN_RES/"
    fi
done

# Ad-hoc code sign all bundles so Apple Silicon (M1/M2/M3/M4) accepts the Universal Binary cleanly.
# Jika cert Developer ID tersedia (VLT_SIGN_IDENTITY), pakai itu + hardened runtime;
# jika tidak, tetap ad-hoc (bukan "signed" Developer ID).
SIGN_IDENTITY="${VLT_SIGN_IDENTITY:-}"
if [ -n "$SIGN_IDENTITY" ]; then
    echo "Signing with Developer ID identity: $SIGN_IDENTITY"
    codesign --force --deep --options runtime --timestamp --sign "$SIGN_IDENTITY" "$STAGE_DIR/VLT Sadalaras.app"
    codesign --force --deep --options runtime --timestamp --sign "$SIGN_IDENTITY" "$STAGE_DIR/VLT Sadalaras.vst3"
    codesign --force --deep --options runtime --timestamp --sign "$SIGN_IDENTITY" "$STAGE_DIR/VLT Sadalaras.component"
else
    echo "No VLT_SIGN_IDENTITY set; applying ad-hoc codesign for Apple Silicon & Intel..."
    codesign --force --deep --sign - "$STAGE_DIR/VLT Sadalaras.app"
    codesign --force --deep --sign - "$STAGE_DIR/VLT Sadalaras.vst3"
    codesign --force --deep --sign - "$STAGE_DIR/VLT Sadalaras.component"
fi

rm -f "$DIST_DIR/$DMG_NAME"
# hdiutil di runner CI kadang gagal "Resource busy"; coba lagi beberapa kali.
for percobaan in 1 2 3 4 5; do
    hdiutil create \
        -volname "VLT Sadalaras" \
        -srcfolder "$STAGE_DIR" \
        -ov \
        -format UDZO \
        "$DIST_DIR/$DMG_NAME" && break
    [ "$percobaan" = 5 ] && exit 1
    sleep 20
done

shasum -a 256 "$DIST_DIR/$DMG_NAME" | sed "s#  $DIST_DIR/#  #" > "$DIST_DIR/$DMG_NAME.sha256"

# Notarisasi opsional: hanya jika profil notarytool sudah disiapkan (VLT_NOTARY_PROFILE).
if [ -n "$SIGN_IDENTITY" ] && [ -n "${VLT_NOTARY_PROFILE:-}" ]; then
    echo "Submitting DMG for notarization using profile: $VLT_NOTARY_PROFILE"
    xcrun notarytool submit "$DIST_DIR/$DMG_NAME" --keychain-profile "$VLT_NOTARY_PROFILE" --wait
    xcrun stapler staple "$DIST_DIR/$DMG_NAME"
fi

echo "Created macOS installer DMG: $DIST_DIR/$DMG_NAME"
echo "Created checksum: $DIST_DIR/$DMG_NAME.sha256"
