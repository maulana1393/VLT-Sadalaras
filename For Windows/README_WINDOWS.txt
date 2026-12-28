========================================================
  VLT SADALARAS v1.6.5 - PANDUAN PENGGUNAAN (WINDOWS)
========================================================

Isi paket siap kirim ini:
1. VLT Sadalaras.exe                  -> Aplikasi Mandiri (langsung klik 2x tanpa DAW)
2. VLT Sadalaras.vst3\                -> Plugin VST3 untuk DAW (FL Studio, Ableton, Cubase, Reaper)
3. Install_VST3.bat                   -> Klik kanan -> Run as Administrator untuk memasang VST3
4. VLT-Sadalaras-Windows-Portable.zip -> Paket ZIP siap kirim ke komputer Windows lain
5. VLT-Sadalaras-Windows-Setup.exe    -> Pemasang otomatis Windows (jika tersedia)
6. Samples\, Assets\, Presets\, Sessions\ -> Pustaka rekaman audio, foto instrumen, preset, dan templat Excel/CSV
7. PANDUAN.md                         -> Panduan lengkap pemasangan dan penggunaan

Cara Mulai Cepat:
- Klik 2x "VLT Sadalaras.exe" untuk langsung membuka aplikasi.
- Pilih alat di daftar kiri, lalu klik pad atau tekan huruf untuk membunyikan.
- Tombol "Panduan" di pojok kanan atas berisi panduan langkah cepat untuk pemakai baru,
  tur lengkap, dan daftar pintasan.
- Arahkan kursor ke tombol, kenop, atau kolom mana pun untuk membaca penjelasan singkat.

Tujuh Langkah untuk Pemakai Baru:
1. Buka aplikasinya (atau muat plugin VST3 di DAW).
2. Pilih alat di daftar kiri.
3. Bunyikan dengan klik pad, huruf papan ketik, atau alat MIDI.
4. Atur lewat tab "SUARA & NADA" (awal bunyi, cara putar) dan "EFEK & RUANG" (penyetara, gaung).
5. Ganti bentuk tampilan lewat tombol "Tampilan" bila perlu.
6. Susun urutan dengan tombol "Susun Pad", lalu seret pad atau tuts.
7. Buka tombol "Panduan" kapan saja untuk melihat panduan lagi.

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

Pembaruan Utama Versi 1.6.5:
1. Tidak perlu lagi memasang Visual C++ Redistributable; komponennya sudah tertanam
   di aplikasi dan plugin VST3.

Pembaruan Utama Versi 1.6.4:
1. Pad dan variasi dari folder Samples bawaan kini bisa dihapus langsung dari
   aplikasi (klik kanan pad -> Hapus Pad / Kosongkan Pad; panel Variasi ->
   klik kanan -> Hapus Variasi Ini dari Sesi...).
2. Berkas audio yang dihapus dari aplikasi TIDAK dihapus dari folder; hanya
   disembunyikan dari bank sehingga tidak dimuat ulang saat aplikasi dibuka lagi.
3. Ctrl+Z (Cmd+Z di macOS) tetap bisa mengurungkan penghapusan, termasuk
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
     (mapping MIDI custom tersimpan pada sesi dan bisa diurungkan dengan Ctrl+Z).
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
1. Paket Alat (.vltalat) Versi 2 dengan manifest.xml:
   - Paket alat kini membawa identitas lengkap: nama alat, kategori, laras, kredit perekam,
     catatan, dan daftar pad, sehingga alat buatan perekam dapat dibagikan dan diimpor utuh.
   - Detail format: docs/FORMAT-VLTALAT-v2.md (ikut dalam paket instalasi).
   - Paket lama tetap dapat diimpor.
2. Polyphony dinaikkan dari 16 menjadi 32 suara agar pola tabuhan rapat tidak terpotong.
3. Build rilis terverifikasi otomatis di Windows, macOS, dan Linux.

Pembaruan Utama Versi 1.4.0:
1. Pemutar Demo Terpadu (Rekaman Audio & MIDI):
   - Klik tombol panah (v) di sebelah tombol DEMO untuk memilih rekaman dari baris DEMO Sesi Excel,
     folder Recordings (termasuk hasil REKAM .WAV terbaru), rekaman pad instrumen aktif,
     Pratinjau Semua Pad Terisi, atau Pola Demo MIDI (dengan Tempo 70 sampai 150 BPM dan Loop).
   - Rekaman demo terpilih dapat langsung diekspor kembali melalui menu Demo.
2. Tambah Pad & Variasi Secara Seketika (Tanpa Tutup-Buka):
   - Klik tombol "+ Pad" di panel Ruang Variasi, atau seret berkas .wav, .aif, .aiff, atau .flac
     ke pad (menambah variasi) maupun ke area kosong (langsung membuat pad baru).
   - Klik kanan tombol variasi (V1, V2, ...) untuk putar, ganti berkas, ekspor berkas, atau hapus variasi.
   - Pad ikut menyala secara langsung saat Demo atau MIDI berbunyi.
3. Sesi Excel (Untuk Tim Rekaman dan Pengarsipan):
   - Mendukung impor dan ekspor .xlsx / .csv, serta "+ Rekaman" banyak berkas sekaligus.
   - Tombol "Putar / Henti" langsung di jendela Sesi Excel untuk mendengarkan pratinjau audio baris terpilih.
   - Tombol "Rapikan Bahasa" menstandarkan ejaan & istilah audio/karawitan tanpa merusak metadata arsip,
     dan dapat dibatalkan kapan saja lewat tombol "Urungkan".
   - Perubahan tersimpan otomatis ke Documents\VLT Sadalaras\Sessions\SESI_TERAKHIR.csv
     dan langsung memperbarui pad serta daftar Demo seketika.
4. Ekspor Arsip Rekaman:
   - Menu "Rekaman..." > "Ekspor Arsip Rekaman Instrumen Ini (.vltalat)" untuk mengemas seluruh rekaman,
     daftar pad, dan foto instrumen aktif agar mudah dibagikan ke Windows maupun macOS.
5. Pintasan Papan Ketik:
   - Ctrl+F: cari pad berdasarkan nama.
   - Ctrl+Z: urungkan perubahan pad, variasi, atau alat terakhir (hingga 30 langkah).
   - Shift + seret pad atau tuts (atau Shift + panah kiri/kanan): susun urutan pad.
   - Esc: tutup panduan interaktif.

6. Fitur Baru:
   - Tampilan TUTS piano untuk semua instrumen (melodis: Slendro/Pelog, ritmis: satu tuts per pad), tombol QWERTY dapat ditahan, Panah atas/bawah untuk oktaf QWERTY, indikator nada MIDI aktif.
   - Warna tuts per oktaf: kuning = variasi, putih = artikulasi, abu-abu = kosong, lengkap dengan legenda.
   - Nama nada dan frekuensi pada setiap tuts mengikuti acuan A4 yang bisa dipilih (baku 440 Hz).
   - AWAL SAMPEL 0-1000 ms langsung berlaku, dan cara putar Klasik / One-Shot (global serta per pad via klik kanan pad, dengan tombol Ikuti Global).
   - Demo Cepat: Putar Rekaman Acak (tanpa ulang sampai kandidat habis), Acak + Loop, Sumber Acak, dan Putar Rekaman Pilihan Sendiri.
   - Susun Ulang Pad pada tampilan PAD, TUTS, dan PIANO 88 (tombol Susun Pad atau Shift + seret): pad lain ikut bergeser dan dapat diurungkan dengan Ctrl+Z.
   - Pop-up panduan otomatis untuk fitur baru, panduan langkah cepat, dan tur 14 langkah.
7. Tampilan PIANO 88 dan Sinkron Tempo DAW:
   - Tombol Tampilan berganti siklus PAD -> TUTS -> PIANO 88 -> PAD. PIANO 88 menampilkan piano
     lengkap A0-C8; kuning = oktaf variasi, putih = oktaf artikulasi, abu-abu = nada kosong.
   - Saat plugin VST3 dipakai di DAW, BPM dan tombol Play/Stop DAW dibaca otomatis. Pola Demo MIDI
     mengikuti tempo dan terkunci ke grid bar (phase-lock). Di Standalone dipakai Tempo Internal.
     Label status tempo tampil di baris keyboard.
   - Rekaman WAV bertag tempo (mis. rebab_120bpm.wav) atau BPM manual lewat klik kanan pad ikut
     tempo DAW: ritmis memakai Varispeed, melodi memakai Jaga Nada (WSOLA, nada tetap).
   - Rekaman hasil REKAM .WAV otomatis diberi tag BPM pada nama berkas.
   - Ekspor rekaman WAV menulis metadata tempo (chunk ACID); menu Demo dapat menyimpan
     Pola Demo MIDI + Tempo Map (.mid).

Catatan Keamanan Windows:
- Jika muncul "Windows protected your PC" saat menjalankan pemasang atau aplikasi,
  klik "More info" lalu klik "Run anyway" (aplikasi internal belum bertanda tangan digital).
