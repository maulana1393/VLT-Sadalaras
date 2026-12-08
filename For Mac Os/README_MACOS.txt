========================================================
  VLT SADALARAS - PANDUAN PENGGUNAAN (FOR MAC OS)
========================================================

Mendukung macOS 11+ (Universal Binary: Apple Silicon M1/M2/M3/M4 & Intel).

Format distribusi macOS:
- VLT-Sadalaras-macOS-Universal.dmg (berisi VLT Sadalaras.app Standalone, VST3, AU .component,
  Samples, Assets, Presets, Sessions, dan Install_Plugins_macOS.command).

Cara Mencetak File .dmg macOS:
1. OPSI OTOMATIS (Tanpa punya Mac):
   Push repository ini ke GitHub (Public atau Private). GitHub Actions (.github/workflows/build.yml)
   akan otomatis meng-compile & menghasilkan "VLT-Sadalaras-macOS-Universal.dmg" di tab Actions -> Artifacts.
   Taruh file .dmg hasil unduhan ke folder "For Mac Os" ini untuk dibagikan.

2. OPSI LANGSUNG DI KOMPUTER MAC:
   Buka Terminal di folder root proyek, lalu jalankan:
     cmake -B build -DCMAKE_BUILD_TYPE=Release
     cmake --build build --config Release --parallel
     ./installer/macos/create_dmg.sh
   File jadi akan tersimpan di dist/VLT-Sadalaras-macOS-Universal.dmg.

Catatan untuk Pengguna Mac (pertama kali buka):
Jika macOS menampilkan peringatan developer tidak dikenal, klik kanan "VLT Sadalaras.app"
lalu pilih "Open" (cukup 1 kali).
