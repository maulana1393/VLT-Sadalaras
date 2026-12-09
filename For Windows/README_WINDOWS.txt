========================================================
  VLT SADALARAS - PANDUAN PENGGUNAAN (FOR WINDOWS)
========================================================

Isi folder ini:
1. VLT Sadalaras.exe                -> Aplikasi Standalone (langsung klik 2x tanpa DAW)
2. VLT Sadalaras.vst3\              -> Plugin VST3 untuk DAW (FL Studio, Ableton, Cubase, Reaper)
3. Install_VST3.bat                 -> Klik kanan -> Run as Administrator untuk memasang VST3 ke sistem
4. VLT-Sadalaras-Windows-Portable.zip -> Paket ZIP siap kirim ke komputer Windows lain
5. Samples\, Assets\, Presets\, Sessions\ -> Library rekaman .wav, foto instrumen, preset, & template Excel/CSV

Cara Pakai Cepat:
- Klik 2x "VLT Sadalaras.exe" untuk langsung memainkan instrumen.
- Klik tombol "Sesi Excel" di bagian atas aplikasi untuk mengimpor & mengedit file Excel (.xlsx / .csv)
  berformat: NO | INTRUMEN | LARAS | MOTIF/RAGAM | TEKNIK / ARTIKULASI | KETERANGAN | MIC | PLAYER.

Sesi Excel (CRUD):
- Perubahan sesi disimpan otomatis ke Documents\VLT Sadalaras\Sessions (SESI_TERAKHIR.csv)
  dan dimuat lagi saat aplikasi dibuka. Template bawaan tidak menimpa sesi Anda.
- "Simpan Sbg..." bisa menyimpan .csv atau .xlsx (Excel).
- "Hapus" meminta konfirmasi dan bisa dibatalkan dengan "Urungkan". Beberapa baris bisa dipilih sekaligus.
- Kolom FILE AUDIO boleh berisi nama berkas saja atau jalur relatif; tanda "! tidak ditemukan" berarti berkasnya belum ketemu.
- Teknik yang sama pada beberapa baris menjadi variasi (round robin) pada SATU pad, bukan pad baru.
- Urutan pad bisa digeser di panel pad (lihat petunjuk di bawah papan pad).

Pemasangan dan penggunaan lengkap: lihat PANDUAN.md di repositori
(https://github.com/maulana1393/VLT-Sadalaras). Ringkas:
- Pemasang: VLT-Sadalaras-Windows-Setup.exe. Jika muncul "Windows protected your PC": More info > Run anyway.
- Tanpa memasang: ekstrak zip portabel, jalankan VLT Sadalaras.exe.

- Pemasang menaruh rekaman, preset, dan templat di C:\ProgramData\VLT Sadalaras.
- Alat musik baru: tulis nama alatnya di kolom INSTRUMEN; masuk ke tombol "Lainnya". "+ Rekaman" menambah banyak .wav sekaligus.

Versi 1.3.0 - kelola alat dan pad langsung di jendela utama:
- Seret file .wav ke sebuah pad = tambah variasi. Seret ke area kosong = pad baru.
- Klik kanan pad: tambah rekaman, ubah nama, hapus pad.
- Tombol "Rekaman...": tambah alat musik baru (muncul di tombol "Lainnya"), ubah nama/hapus alat, buka folder.
- Ctrl+Z (Windows) / Cmd+Z (Mac): urungkan perubahan pad. Rekaman... > Ganti foto instrumen, Bantuan dan pintasan.
- Alat baru bisa dibuat bernada (pad 1 2 3 5 6 untuk Slendro, 1-7 untuk Pelog) atau pad bebas.
- Paket alat (.vltalat): Rekaman... > Ekspor alat ini sebagai paket / Impor paket alat. Ctrl/Cmd+F: cari pad. Pad terisi menampilkan gelombang mini.
