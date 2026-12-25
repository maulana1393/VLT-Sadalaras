========================================================
  VLT SADALARAS v1.6.4 - PANDUAN INSTALASI (MACOS)
========================================================

Diuji dan dibangun native sebagai Universal Binary untuk:
- macOS 11 hingga macOS 15+ (Sequoia / Sonoma / Ventura)
- Apple Silicon (M1 / M2 / M3 / M4) dan Intel

Cara Memasang di macOS:
1. Klik 2x berkas "VLT-Sadalaras-macOS-Universal.dmg".
2. Di dalam jendela DMG, pilih salah satu cara:
   - Cara 1 (Direkomendasikan: Standalone + VST3 + AU + Pustaka Lengkap):
     Klik 2x "Install_Plugins_macOS.command".
     Jika macOS meminta konfirmasi berkas dari internet, klik kanan berkas lalu pilih "Buka"
     (atau lewat Terminal: bash "/Volumes/VLT Sadalaras/Install_Plugins_macOS.command").
     Skrip memasang semua komponen lalu langsung membuka aplikasi.
   - Cara 2 (Aplikasi Mandiri saja):
     Seret "VLT Sadalaras.app" ke folder "Applications".
3. Jika macOS menampilkan peringatan "tidak dapat diverifikasi" (cukup 1 kali):
   Buka Terminal lalu jalankan:
     xattr -cr "/Applications/VLT Sadalaras.app"
     open "/Applications/VLT Sadalaras.app"
   Atau buka Pengaturan Sistem -> Privasi & Keamanan -> klik "Tetap Buka".
4. Di DAW, pindai ulang plugin bila perlu. Pustaka (Samples, Assets, Presets, Sessions)
   sudah tertanam di dalam bundle .app, .vst3, dan .component sehingga plugin langsung
   siap pakai; aplikasi Standalone otomatis mengaktifkan semua MIDI input saat dibuka.

Lokasi Terpasang:
- Aplikasi Mandiri : /Applications/VLT Sadalaras.app
- Plugin VST3      : ~/Library/Audio/Plug-Ins/VST3/VLT Sadalaras.vst3
- Plugin AU        : ~/Library/Audio/Plug-Ins/Components/VLT Sadalaras.component
- Pustaka & Sesi   : ~/Documents/VLT Sadalaras/ (Samples, Assets, Presets, Sessions, Recordings)
- Cadangan pustaka : ~/Library/Application Support/VLT Sadalaras/

Panduan Tujuh Langkah untuk Pemakai Baru:
1. Buka aplikasinya (atau muat plugin VST3/AU di DAW).
2. Pilih alat di daftar kiri.
3. Bunyikan dengan klik pad, huruf papan ketik, atau alat MIDI.
4. Atur lewat tab "SUARA & NADA" (awal bunyi, cara putar) dan "EFEK & RUANG" (penyetara, gaung).
5. Ganti bentuk tampilan lewat tombol "Tampilan" bila perlu.
6. Susun urutan dengan tombol "Susun Pad", lalu seret pad atau tuts.
7. Buka tombol "Panduan" di pojok kanan atas kapan saja untuk panduan langkah cepat, tur lengkap,
   dan daftar pintasan.

Semua setelan tersimpan otomatis. Tidak ada tombol Simpan yang perlu ditekan.

Arti Warna Tuts:
- Kuning: oktaf 1, pad variasi (pukulan atau nada utama).
- Putih: oktaf 2, pad artikulasi (pukulan lanjutan atau penutup).
- Abu-abu: belum ada rekaman.
Legenda warna selalu tampil di bawah keyboard. Setiap tuts juga menampilkan nama nada dan
frekuensinya mengikuti acuan A4 (baku 440 Hz, bisa diganti 438-446 Hz di baris keyboard).

Pembaruan Utama Versi 1.6.1:
1. Geser pad pada tampilan PIANO 88 kini berfungsi:
   - Seret tuts berisi rekaman ke tuts lain (mode Susun Pad aktif atau Shift + seret):
     seluruh rekaman pindah ke tuts tujuan, tuts asal menjadi kosong, dan urutan nada
     tetap mengikuti pitch A0-C8. Galat (mis. tuts asal kosong) ditampilkan sebagai pesan.
   - Klik tuts saat mode Susun Pad aktif tetap membunyikan pad (perbaikan area klik
     agar tepat pada tuts yang digambar).
2. Impor Excel/CSV mode Gabung:
   - Tombol "Impor" di jendela Sesi kini menanyakan: Gabungkan ke sesi aktif (default)
     atau Ganti seluruh sesi. Mode gabung menambah baris baru tanpa menghapus baris
     yang sudah ada, dan menampilkan ringkasan "N baris ditambahkan; M dilewati".
   - Baris yang benar-benar kosong otomatis dilewati.

Pembaruan Utama Versi 1.6.4:
1. Pad dan variasi dari folder Samples bawaan kini bisa dihapus langsung dari
   aplikasi (klik kanan pad -> Hapus Pad / Kosongkan Pad; panel Variasi ->
   klik kanan -> Hapus Variasi Ini dari Sesi...).
2. Berkas audio yang dihapus dari aplikasi TIDAK dihapus dari folder; hanya
   disembunyikan dari bank sehingga tidak dimuat ulang saat aplikasi dibuka lagi.
3. Cmd+Z (Ctrl+Z di Windows/Linux) tetap bisa mengurungkan penghapusan, termasuk
   mengembalikan berkas yang disembunyikan.

Pembaruan Utama Versi 1.6.3:
1. Seluruh 88 tuts piano kini aktif untuk sampling:
   - Sebelumnya pad hanya menumpuk di C3-F3; kini berkas audio bisa ditaruh di tuts
     mana pun dari A0 sampai C8, termasuk tuts hitam (kres/mol).
   - Tuts yang sudah terisi tetap MENGGANTI bunyi (1 tuts = 1 bunyi).
2. Geser rekaman antar tuts memindahkan SELURUH isi pad (semua variasi), bukan satu
   bunyi saja; tuts tujuan yang terisi BERTUKAR utuh tanpa ada variasi hilang.
3. Pesan konfirmasi geser di piano kini menjelaskan nada tujuan dan bahwa semua
   variasi ikut pindah (sebelumnya pesan "Urutan pad diperbarui" yang menyesatkan).

Pembaruan Utama Versi 1.6.2:
1. Aturan 1 tuts = 1 bunyi pada Piano 88:
   - Menaruh berkas audio ke tuts yang sudah terisi kini MENGGANTI bunyi tuts itu,
     bukan menambah variasi. Tuts hitam (kres/mol) juga bisa diisi audio.
   - Jika lebih dari satu berkas dijatuhkan sekaligus, hanya berkas pertama yang
     dipakai dan aplikasi memberi peringatan.
2. Geser rekaman antar tuts tidak lagi menghasilkan dua bunyi pada satu tuts:
   - Tuts tujuan yang sudah terisi akan BERTUKAR isi dengan tuts asal (audio asal
     pindah ke tujuan, audio tujuan pindah ke asal).
   - Sisa variasi ganda dari sesi lama otomatis dirapikan menjadi satu bunyi per tuts.

Pembaruan Utama Versi 1.6.0:
1. Piano 88 menjadi tampilan utama:
   - Saat pertama dibuka, tampilan awal adalah piano lengkap A0-C8, sama untuk semua instrumen.
   - Tombol "Tampilan" berganti langsung Piano 88 dan Pad; pilihan tersimpan global dan
     berlaku pada semua instrumen (TUTS tetap tersedia sebagai mode lanjutan).
2. Menaruh audio pada nada pilihan:
   - Seret berkas .wav, .aif, .aiff, atau .flac ke tuts piano. Tuts yang sudah terisi
     menambah variasi bunyi; tuts kosong langsung dibuatkan nada baru pada nada itu
     (mapping MIDI custom tersimpan pada sesi dan bisa diurungkan dengan Cmd+Z).
   - Nada rekaman tidak diubah secara otomatis (tanpa konversi 12-TET).
3. Geser rentang piano per oktaf:
   - Tombol "- Oktaf" / "+ Oktaf" menggeser tampilan piano satu oktaf, berhenti di batas
     A0-C8 tanpa berputar. Menggeser tampilan tidak mengubah posisi rekaman tersimpan.
4. Pusat Bantuan pilihan-topik:
   - Menu "Panduan" > "Tanya tentang aplikasi" membuka daftar topik: memasukkan audio,
     menggeser oktaf, mendengar bunyi, beralih Piano/Pad, dan mengganti/menghapus audio.
   - Setiap jawaban menyorot bagian layar yang terkait dan bisa ditutup kapan saja.
5. Paket Alat (.vltalat) Versi 2 dengan manifest.xml tetap bisa diimpor dari versi lama,
   dan polyphony 32 suara dipertahankan.

Pembaruan Utama Versi 1.5.0:
1. Paket Alat (.vltalat) Versi 2 dengan manifest.xml: nama alat, kategori, laras, kredit perekam,
   catatan, dan daftar pad ikut di dalam paket sehingga alat buatan perekam dapat dibagikan utuh.
   Detail format: docs/FORMAT-VLTALAT-v2.md (ikut dalam paket instalasi). Paket lama tetap dapat diimpor.
2. Polyphony dinaikkan dari 16 menjadi 32 suara agar pola tabuhan rapat tidak terpotong.
3. Build rilis terverifikasi otomatis di Windows, macOS, dan Linux.

Pembaruan Utama Versi 1.4.0:
1. Sambutan Awal, Panduan Langkah Cepat untuk Pemakai Baru, Tur Interaktif 14 Langkah (tombol "Panduan"), tooltip seluruh tombol, serta penjelasan singkat pada setiap tombol yang diklik.
2. Pemutar Demo Terpadu (tombol panah "v" di sebelah DEMO):
   - Memutar rekaman audio dari baris DEMO Sesi Excel, folder Recordings (termasuk hasil REKAM .WAV),
     pad instrumen aktif, Pratinjau Semua Pad Terisi, atau Pola Demo MIDI (mengikuti BPM DAW atau
     Tempo Internal 70-150 BPM, rentang penuh 20-300 BPM, & Loop).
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
   - Shift + seret pad atau tuts (atau Shift + panah kiri/kanan): susun urutan pad.
   - Esc: tutup panduan interaktif.
7. Fitur Baru:
   - Tampilan TUTS piano untuk semua instrumen (melodis: Slendro/Pelog, ritmis: satu tuts per pad), tombol QWERTY dapat ditahan, Panah atas/bawah untuk oktaf QWERTY, indikator nada MIDI aktif.
   - Warna tuts per oktaf: kuning = variasi, putih = artikulasi, abu-abu = kosong, lengkap dengan legenda.
   - Nama nada dan frekuensi pada setiap tuts mengikuti acuan A4 yang bisa dipilih (baku 440 Hz).
   - AWAL SAMPEL 0-1000 ms langsung berlaku, dan cara putar Klasik / One-Shot (global serta per pad via klik kanan pad, dengan tombol Ikuti Global).
   - Demo Cepat: Putar Rekaman Acak (tanpa ulang sampai kandidat habis), Acak + Loop, Sumber Acak, dan Putar Rekaman Pilihan Sendiri.
   - Susun Ulang Pad pada tampilan PAD, TUTS, dan PIANO 88 (tombol Susun Pad atau Shift + seret): pad lain ikut bergeser dan dapat diurungkan dengan Cmd+Z.
   - Pop-up panduan otomatis untuk fitur baru, panduan langkah cepat, dan tur 14 langkah.
8. Tampilan PIANO 88 dan Sinkron Tempo DAW (VST3/AU):
   - Tombol Tampilan berganti siklus PAD -> TUTS -> PIANO 88 -> PAD. PIANO 88 menampilkan piano
     lengkap A0-C8; kuning = oktaf variasi, putih = oktaf artikulasi, abu-abu = nada kosong.
   - Saat plugin VST3/AU dipakai di DAW, BPM dan tombol Play/Stop DAW dibaca otomatis. Pola Demo
     MIDI mengikuti tempo dan terkunci ke grid bar (phase-lock). Di Standalone dipakai Tempo Internal.
     Label status tempo tampil di baris keyboard.
   - Rekaman WAV bertag tempo (mis. rebab_120bpm.wav) atau BPM manual lewat klik kanan pad ikut
     tempo DAW: ritmis memakai Varispeed, melodi memakai Jaga Nada (WSOLA, nada tetap).
   - Rekaman hasil REKAM .WAV otomatis diberi tag BPM pada nama berkas.
   - Ekspor rekaman WAV menulis metadata tempo (chunk ACID); menu Demo dapat menyimpan
     Pola Demo MIDI + Tempo Map (.mid).

Membangun Ulang DMG di Mac (dari kode sumber):
- Pastikan CMake dan Xcode Command Line Tools terpasang (`xcode-select --install`).
- Dari folder proyek, jalankan:
    bash "For Mac Os/Build_macOS_DMG.command"
- Skrip mengompilasi Universal Binary (Intel + Apple Silicon), menjalankan uji otomatis
  VLTSadalarasTests, lalu membuat ulang VLT-Sadalaras-macOS-Universal.dmg di For Mac Os/.
- Codesign memakai ad-hoc bila VLT_SIGN_IDENTITY tidak disetel (bukan Developer ID);
  notarisasi opsional lewat VLT_NOTARY_PROFILE.
