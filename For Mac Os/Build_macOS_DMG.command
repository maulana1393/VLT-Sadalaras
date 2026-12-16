#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

echo "=========================================="
echo "  VLT Sadalaras - macOS Universal Builder"
echo "=========================================="

# Aktifkan uji headless agar build macOS memverifikasi fitur yang sama dengan Windows.
cmake -B build -DCMAKE_BUILD_TYPE=Release -DVLT_BUILD_TESTS=ON
cmake --build build --config Release --parallel

TEST_BIN="$ROOT_DIR/build/VLTSadalarasTests_artefacts/Release/VLTSadalarasTests"
if [ ! -x "$TEST_BIN" ]; then
    TEST_BIN="$(find "$ROOT_DIR/build" -type f -name VLTSadalarasTests -perm -111 | head -n 1 || true)"
fi
if [ -z "${TEST_BIN:-}" ] || [ ! -x "$TEST_BIN" ]; then
    echo "ERROR: VLTSadalarasTests tidak ditemukan di folder build."
    exit 1
fi

echo "Menjalankan uji otomatis..."
"$TEST_BIN"

chmod +x installer/macos/create_dmg.sh installer/macos/Install_Plugins_macOS.command
./installer/macos/create_dmg.sh

cp -f dist/VLT-Sadalaras-macOS-Universal.dmg "For Mac Os/"
echo ""
echo "Selesai! File installer siap kirim tersedia di:"
echo "  $ROOT_DIR/For Mac Os/VLT-Sadalaras-macOS-Universal.dmg"
read -p "Tekan Enter untuk menutup..."
