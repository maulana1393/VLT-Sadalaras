#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

echo "=========================================="
echo "  VLT Sadalaras - macOS Universal Builder"
echo "=========================================="

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
chmod +x installer/macos/create_dmg.sh
./installer/macos/create_dmg.sh

cp -f dist/VLT-Sadalaras-macOS-Universal.dmg "For Mac Os/"
echo ""
echo "Selesai! File installer siap kirim tersedia di:"
echo "  $ROOT_DIR/For Mac Os/VLT-Sadalaras-macOS-Universal.dmg"
read -p "Tekan Enter untuk menutup..."
