========================================================
  VLT SADALARAS - PANDUAN INSTALASI (FOR MAC OS)
========================================================

Diuji & di-build native untuk:
- macOS Sequoia 15.6.1+ (mendukung macOS 11 hingga 15+)
- Apple Silicon (M1 / M1 Pro / M2 / M3 / M4) & Intel (Universal Binary)
- Layar Liquid Retina XDR (HiDPI)

Cara Install Cepat di macOS Sequoia 15.6.1 (Apple M1 Pro):
1. Klik 2x file "VLT-Sadalaras-macOS-Universal.dmg".
2. Di dalam jendela DMG:
   - Cara 1 (Paling Lengkap - Standalone + VST3 + AU + Library):
     Jalankan "Install_Plugins_macOS.command".
     (Jika Sequoia menampilkan peringatan keamanan pada file .command:
     buka Pengaturan Sistem -> Privasi & Keamanan -> klik "Tetap Buka" / "Open Anyway",
     atau buka Terminal lalu ketik: bash "/Volumes/VLT Sadalaras/Install_Plugins_macOS.command")
   - Cara 2 (Standalone saja):
     Drag "VLT Sadalaras.app" ke folder "Applications".
     Jika muncul peringatan Sequoia saat pertama dibuka, buka:
     Pengaturan Sistem -> Privasi & Keamanan -> klik "Tetap Buka" (cukup 1 kali).

Lokasi terpasang:
- Standalone : /Applications/VLT Sadalaras.app
- VST3       : ~/Library/Audio/Plug-Ins/VST3/VLT Sadalaras.vst3
- AU         : ~/Library/Audio/Plug-Ins/Components/VLT Sadalaras.component
- Library    : ~/Documents/VLT Sadalaras/ (Samples, Assets, Presets, Sessions)

Sesi Excel (CRUD):
- Sesi disimpan otomatis ke ~/Documents/VLT Sadalaras/Sessions (SESI_TERAKHIR.csv) dan dimuat lagi saat aplikasi dibuka.
- "Simpan Sbg..." bisa menyimpan .csv atau .xlsx. "Hapus" meminta konfirmasi dan bisa di-"Urungkan".
- Teknik yang sama pada beberapa baris menjadi variasi pada satu pad.

Langkah Terminal (disarankan):
  bash "/Volumes/VLT Sadalaras/Install_Plugins_macOS.command"
Jika aplikasi tetap ditolak macOS:
  xattr -cr "/Applications/VLT Sadalaras.app"
  open "/Applications/VLT Sadalaras.app"
Panduan lengkap: PANDUAN.md di repositori.

Alat musik baru: tulis nama alatnya di kolom INSTRUMEN; masuk ke tombol "Lainnya". "+ Rekaman" menambah banyak .wav sekaligus.

Versi 1.3.0 - kelola alat dan pad langsung di jendela utama:
- Seret file .wav ke sebuah pad = tambah variasi. Seret ke area kosong = pad baru.
- Klik kanan pad: tambah rekaman, ubah nama, hapus pad.
- Tombol "Rekaman...": tambah alat musik baru (muncul di tombol "Lainnya"), ubah nama/hapus alat, buka folder.
- Ctrl+Z (Windows) / Cmd+Z (Mac): urungkan perubahan pad. Rekaman... > Ganti foto instrumen, Bantuan dan pintasan.
- Alat baru bisa dibuat bernada (pad 1 2 3 5 6 untuk Slendro, 1-7 untuk Pelog) atau pad bebas.
- Paket alat (.vltalat): Rekaman... > Ekspor alat ini sebagai paket / Impor paket alat. Ctrl/Cmd+F: cari pad. Pad terisi menampilkan gelombang mini.
