========================================================
  VLT SADALARAS v1.4.0 - PANDUAN INSTALASI (MACOS)
========================================================

Diuji dan dibangun native sebagai Universal Binary untuk:
- macOS 11 hingga macOS 15+ (Sequoia / Sonoma / Ventura)
- Apple Silicon (M1 / M2 / M3 / M4) dan Intel

Cara Memasang di macOS:
1. Klik 2x berkas "VLT-Sadalaras-macOS-Universal.dmg".
2. Di dalam jendela DMG, pilih salah satu cara:
   - Cara 1 (Direkomendasikan: Standalone + VST3 + AU + Pustaka Lengkap):
     Buka Terminal, lalu jalankan:
       bash "/Volumes/VLT Sadalaras/Install_Plugins_macOS.command"
   - Cara 2 (Aplikasi Mandiri saja):
     Seret "VLT Sadalaras.app" ke folder "Applications".
3. Jika macOS menampilkan peringatan "tidak dapat diverifikasi" (cukup 1 kali):
   Buka Terminal lalu jalankan:
     xattr -cr "/Applications/VLT Sadalaras.app"
     open "/Applications/VLT Sadalaras.app"
   Atau buka Pengaturan Sistem -> Privasi & Keamanan -> klik "Tetap Buka".

Lokasi Terpasang:
- Aplikasi Mandiri : /Applications/VLT Sadalaras.app
- Plugin VST3      : ~/Library/Audio/Plug-Ins/VST3/VLT Sadalaras.vst3
- Plugin AU        : ~/Library/Audio/Plug-Ins/Components/VLT Sadalaras.component
- Pustaka & Sesi   : ~/Documents/VLT Sadalaras/ (Samples, Assets, Presets, Sessions, Recordings)

Pembaruan Utama Versi 1.4.0:
1. Sambutan Awal, Tur Interaktif 8 Langkah (tombol "Panduan"), Tooltip 100% aktif,
   serta pop-up informasi fungsi pada setiap tombol yang diklik.
2. Pemutar Demo Terpadu (tombol panah "v" di sebelah DEMO):
   - Memutar rekaman audio dari baris DEMO Sesi Excel, folder Recordings (termasuk hasil REKAM .WAV),
     pad instrumen aktif, Pratinjau Semua Pad Terisi, atau Pola Demo MIDI (Tempo 70-150 BPM & Loop).
   - Rekaman demo terpilih dapat langsung disimpan/diekspor kembali.
3. Tambah Pad & Variasi Seketika (Tanpa Tutup-Buka):
   - Tombol "+ Pad" atau seret berkas .wav, .aif, .aiff, .flac ke pad / area kosong.
   - Klik kanan tombol variasi (V1, V2, ...) untuk putar, ganti berkas, ekspor, atau hapus variasi.
   - Pad menyala secara langsung saat Demo atau MIDI berbunyi.
4. Sesi Excel & Pratinjau Audio Langsung:
   - Tombol "Putar / Henti" pada baris terpilih untuk mengecek rekaman tanpa menutup Sesi Excel.
   - Tombol "Rapikan Bahasa" menstandarkan ejaan & istilah audio/karawitan tanpa merusak data arsip,
     dilengkapi tombol "Urungkan".
5. Ekspor Arsip Rekaman (.vltalat):
   - Menu "Rekaman..." > "Ekspor Arsip Rekaman Instrumen Ini (.vltalat)" untuk berbagi alat dan rekaman
     lintas macOS dan Windows.
6. Pintasan Papan Ketik macOS:
   - Cmd+F: cari pad berdasarkan nama.
   - Cmd+Z: urungkan perubahan pad, variasi, atau alat terakhir (hingga 30 langkah).
   - Shift + seret pad (atau Shift + panah kiri/kanan): susun urutan pad.
   - Esc: tutup panduan interaktif.
