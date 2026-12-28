# VLT Sadalaras: Panduan Pemasangan dan Penggunaan

Unduh versi terbaru di https://github.com/maulana1393/VLT-Sadalaras/releases/latest

Panduan ini untuk versi **1.6.5**.

## Windows 10 / 11 (64-bit)

Paket rilis resmi menyertakan manifest checksum per platform (`SHA256SUMS-Windows.txt`, `SHA256SUMS-macOS.txt`, atau `SHA256SUMS-Linux.txt`). Gunakan checksum tersebut bila Anda ingin memastikan berkas unduhan sama dengan berkas yang diterbitkan.

**Cara termudah: pemasang (installer)**
1. Unduh `VLT-Sadalaras-Windows-Setup.exe`, lalu klik dua kali.
2. Jika Windows menampilkan "Windows protected your PC": klik **More info**, lalu **Run anyway** (aplikasi belum bertanda tangan digital).
3. Ikuti langkah pemasang. Aplikasi mandiri dan plugin VST3 terpasang, serta berkas rekaman, preset, dan templat sesi disalin ke `C:\ProgramData\VLT Sadalaras`.
4. Buka lewat menu Start: **VLT Sadalaras**.

Sejak 1.6.5 tidak perlu memasang Visual C++ Redistributable; komponennya sudah tertanam di aplikasi dan plugin.

**Tanpa memasang: paket portabel (.zip)**
1. Unduh `VLT-Sadalaras-Windows-Portable.zip`, klik kanan, lalu pilih **Extract All**.
2. Jalankan `VLT Sadalaras.exe` dari folder hasil ekstrak.
3. Untuk plugin di DAW: klik kanan `Install_VST3.bat`, pilih **Run as administrator**, lalu jalankan **Rescan plugins** di DAW Anda.

## macOS 11 atau Lebih Baru (Intel dan Apple Silicon)

1. Unduh `VLT-Sadalaras-macOS-Universal.dmg`, lalu klik dua kali.
2. Di jendela DMG, klik dua kali `Install_Plugins_macOS.command`. Jika macOS meminta konfirmasi karena berkas berasal dari internet, klik kanan berkas lalu pilih **Buka** (atau jalankan lewat Terminal: `bash "/Volumes/VLT Sadalaras/Install_Plugins_macOS.command"`).

   Skrip ini memasang aplikasi ke `/Applications`, plugin VST3 dan Audio Unit, menyalin pustaka ke `~/Documents/VLT Sadalaras` (serta cadangan di `~/Library/Application Support/VLT Sadalaras`), lalu membuka aplikasi. Pustaka (`Samples`, `Assets`, `Presets`, `Sessions`) juga sudah tertanam di dalam bundle `.app`, `.vst3`, dan `.component`, sehingga plugin langsung berbunyi begitu dipindai DAW.
3. Jika macOS menolak membuka aplikasi ("tidak dapat diverifikasi"), jalankan:

   ```bash
   xattr -cr "/Applications/VLT Sadalaras.app"
   open "/Applications/VLT Sadalaras.app"
   ```

   Atau klik kanan aplikasi, pilih **Buka**, lalu **Buka** lagi. Alternatif lain: **Pengaturan Sistem, Privasi & Keamanan, Tetap Buka** (cukup dilakukan sekali).
4. Di DAW, lakukan pemindaian ulang plugin (Logic: otomatis; Ableton/Reaper: Rescan). Aplikasi Standalone otomatis mengaktifkan seluruh perangkat MIDI input yang terpasang saat dibuka (termasuk yang dicolokkan belakangan); di DAW, MIDI mengikuti host. Semua fitur (PIANO 88, tur 14 langkah, tempo DAW/internal, WAV ikut tempo) langsung aktif tanpa penyetelan tambahan.

## Linux (x86_64)

Butuh Ubuntu 22.04 atau lebih baru, atau distro setara (GLIBC 2.35 ke atas).

1. Unduh `VLT-Sadalaras-Linux-x86_64.tar.gz`, lalu ekstrak ke folder pilihan Anda.
2. Di folder hasil ekstrak, jalankan `bash install.sh` (tanpa sudo). Aplikasi, plugin VST3 (`~/.vst3`) dan LV2 (`~/.lv2`), serta pustaka (`~/Documents/VLT Sadalaras`) terpasang. Rekaman, preset, dan sesi yang sudah ada tidak ditimpa.
3. Buka **VLT Sadalaras** dari menu aplikasi, lalu pindai ulang plugin di DAW Anda. Tanpa memasang, berkas `VLT Sadalaras` juga bisa dijalankan langsung dari folder hasil ekstrak.
4. Gunakan `SHA256SUMS-Linux.txt` untuk memeriksa integritas unduhan bila diperlukan.

**Membangun sendiri dari kode sumber di Mac (opsional):**
```bash
bash "For Mac Os/Build_macOS_DMG.command"
```
Perintah tersebut mengompilasi Universal Binary (Intel + Apple Silicon), menjalankan uji otomatis `VLTSadalarasTests`, lalu membuat ulang `VLT-Sadalaras-macOS-Universal.dmg` di folder `For Mac Os/`. Tekan `Cmd+Q` di Logic/GarageBand bila AU baru tidak langsung terbaca, lalu buka ulang DAW.

## Mulai untuk Pemakai Baru

Bila baru pertama kali memakai VLT Sadalaras, cukup ikuti tujuh langkah ini:

1. **Buka aplikasinya.** Di Windows: `VLT Sadalaras.exe`. Di macOS: `VLT Sadalaras.app`. Di Linux: `VLT Sadalaras`. Di DAW: muat plugin VST3, AU (macOS), atau LV2 (Linux).
2. **Pilih alat** di daftar kiri. Foto dan pad-nya langsung muncul.
3. **Bunyikan** dengan klik pad, huruf papan ketik, atau alat MIDI.
4. **Atur** lewat tab **SUARA & NADA** (awal bunyi, cara putar) dan tab **EFEK & RUANG** (penyetara, gaung).
5. **Ganti tampilan** dengan tombol **Tampilan** bila ingin bentuk pad, tuts, atau piano.
6. **Susun urutan** dengan tombol **Susun Pad** lalu seret pad atau tuts.
7. **Buka tombol Panduan** di kanan atas kapan saja untuk panduan langkah cepat, tur lengkap, dan daftar pintasan.

Setelan tersimpan otomatis; tidak ada tombol Simpan yang perlu ditekan.

### Arti Warna Tuts

- **Kuning:** oktaf 1, berisi pad variasi (pukulan atau nada utama).
- **Putih:** oktaf 2, berisi pad artikulasi (pukulan lanjutan atau penutup).
- **Abu-abu:** belum ada rekaman pada nada itu.

Legenda warna selalu terlihat di bawah keyboard. Setiap tuts juga menampilkan nama nada dan frekuensinya mengikuti acuan **A4** yang dipilih (baku **440 Hz**). Ganti acuan lewat daftar di baris keyboard bila perlu; frekuensi hanya rujukan, rekaman tidak diubah nadanya.

## Panduan Cepat Memakai Aplikasi

1. **Sambutan Awal dan Tur Interaktif:** Saat pertama kali dibuka, VLT Sadalaras menampilkan pop-up sambutan dan **Tur Panduan Interaktif 14 Langkah** yang menyorot langsung setiap bagian layar (termasuk PIANO 88, sinkron tempo DAW, dan rekaman WAV ikut tempo). Anda dapat membukanya kembali kapan saja lewat tombol **Panduan** di kanan atas, termasuk submenu **Tur Fitur Baru**, serta mengarahkan kursor ke tombol atau kenop mana pun untuk membaca tooltip fungsinya.
2. **Pilih Instrumen dan Laras:** Pilih instrumen bawaan (**Kendang**, **Slompret**, **Gong**, **Kenong** / Kethuk, **Angklung**, **Bonang**, **Ketipung**, **Senggak**) atau **Lainnya** (untuk alat musik tambahan), lalu pilih laras **SLENDRO** atau **PELOG** untuk instrumen melodis.
3. **Mainkan Instrumen:** Klik pad, tahan tombol huruf pada papan ketik komputer (pemetaan QWERTY dapat ditahan seperti menahan tuts), atau gunakan controller MIDI. Di aplikasi mandiri (Standalone), semua keyboard/controller MIDI yang terpasang langsung diaktifkan otomatis saat aplikasi dibuka; di DAW, MIDI mengikuti host. Pad ikut menyala secara langsung saat Demo atau MIDI berbunyi. Tombol **Tampilan** berganti siklus **PAD → TUTS → PIANO 88 → PAD**: TUTS menampilkan tuts piano untuk semua instrumen (melodis: 15 tuts Slendro / 21 tuts Pelog; ritmis: satu tuts per pad); **PIANO 88** menampilkan piano lengkap A0–C8 dengan warna kuning (oktaf variasi), putih (oktaf artikulasi), dan abu-abu untuk nada kosong, disertai legenda di bawah keyboard. `Panah atas/bawah` menggeser oktaf QWERTY, dan indikator nada MIDI tampil di baris keyboard.
4. **Awal Sampel & Cara Putar:** Panel **SUARA & NADA** menyediakan **AWAL SAMPEL** (0–1000 ms) yang langsung berlaku untuk semua pad, serta cara putar **Otomatis** (mengikuti jenis alat), **Klasik** (berhenti mengikuti pelepasan tuts), atau **One-Shot** (diputar penuh sampai rekaman habis). Bila sebuah pad punya setelan sendiri, keterangannya muncul di bawah slider dan tombol **Ikuti Global** mengembalikannya. Klik kanan pad untuk mengatur pad tersebut, atau memakai seluruh setelan global. Setelan per pad tersimpan di `settings.xml`.
5. **Pemutar Demo (Rekaman Audio dan MIDI):**
   - Klik tombol panah (**v**) di samping tombol **DEMO** untuk memilih sumber Demo:
     - **Demo Cepat:** **Putar Rekaman Acak** (tidak mengulang sampai semua kandidat habis), **Acak + Loop**, **Sumber Acak** (centang Sesi DEMO / Recordings / Pad Instrumen Aktif), dan **Putar Rekaman Pilihan Sendiri**.
     - **Rekaman Demo (Sesi Excel):** seluruh berkas audio yang dimasukkan pada baris ber-instrumen `DEMO`.
     - **Rekaman Tersimpan (`Recordings`):** seluruh rekaman audio di folder `Recordings`, termasuk hasil tombol **REKAM .WAV** yang baru saja selesai (langsung muncul tanpa menutup aplikasi).
     - **Rekaman Pad Instrumen Aktif:** memutar langsung berkas audio dari salah satu pad instrumen aktif.
     - **Pratinjau Semua Pad Terisi:** memutar berurutan seluruh pad terisi pada instrumen aktif.
     - **Pola Demo MIDI Bawaan** (mengikuti tempo DAW atau pilihan **Tempo Internal 70–150 BPM**) atau **Muat Berkas MIDI (`.mid`)**.
   - **Sinkron Tempo DAW:** Saat dipakai sebagai VST3/AU, BPM, posisi bar, dan tombol Play/Stop DAW dibaca otomatis. Pola Demo MIDI mengikuti tempo DAW dan terkunci ke grid bar (phase-lock). Label di baris keyboard menunjukkan `DAW x BPM • TERSINKRON`, `DAW x BPM • SIAP TRANSPORT`, `DAW x BPM • MANUAL`, atau `Tempo Internal x BPM` saat Standalone. Sinkron bisa dilepas lewat menu Demo > Tempo.
   - Pilih **Pilih dan Tambahkan Berkas Audio Demo...** untuk langsung menambahkan sekaligus memutar berkas `.wav`, `.aif`, `.aiff`, atau `.flac`.
   - Pilih **Simpan / Ekspor Rekaman Demo Terpilih...** untuk menyalin berkas rekaman demo ke lokasi tujuan lain (WAV diekspor dengan metadata tempo).
   - Pilih **Simpan Pola Demo MIDI + Tempo Map (.mid)...** untuk menyimpan pola Demo MIDI aktif beserta tempo map-nya.
6. **Tambah Pad dan Variasi Secara Seketika:**
   - Klik tombol **+ Pad** di panel Ruang Variasi, atau seret berkas audio (`.wav`, `.aif`, `.aiff`, `.flac`) ke area kosong papan pad untuk langsung membuat pad baru (tanpa perlu menutup dan membuka ulang aplikasi).
   - Seret berkas audio ke pad yang sudah ada untuk menambahkannya sebagai variasi (`V1`, `V2`, ...).
   - **Klik kanan tombol variasi (`V1`, `V2`, ...):** putar variasi, ganti berkas audio variasi, ekspor berkas audio variasi, hapus variasi dari sesi (metadata arsip tetap aman bila merupakan variasi terakhir), atau buka lokasi berkas di folder.
   - **Klik kanan pad:** tambah rekaman, ubah nama pad, atur mode Klasik/One-Shot & awal sampel pad, atur **Tempo Asli (BPM)** dan **Cara Mengikuti Tempo** (Otomatis / Varispeed / Jaga Nada), kosongkan atau hapus pad, atau buat pad baru.
   - **Rekaman WAV Ikut Tempo:** rekaman yang namanya bertag tempo (mis. `rebab_120bpm.wav`) atau BPM-nya diatur manual akan mengikuti BPM DAW/tempo efektif. Instrumen ritmis memakai **Varispeed** (nada ikut bergeser), instrumen melodi memakai **Jaga Nada / WSOLA** (nada tetap). Rekaman hasil tombol **REKAM .WAV** otomatis diberi tag BPM pada namanya (`..._<BPM>bpm.wav`).
7. **Atur Urutan Pad:** Aktifkan tombol **Susun Pad**, lalu seret pad atau tuts ke posisi baru; cara ini berlaku untuk tampilan PAD, TUTS, maupun PIANO 88. `Shift` + seret dan `Shift` + panah kiri/kanan juga bisa dipakai. Urutan tersimpan otomatis, ikut tersimpan pada preset instrumen aktif, dan bisa diurungkan dengan `Ctrl+Z` / `Cmd+Z`.
8. **Menu Rekaman... dan Ekspor Arsip:**
   - **Tambah Alat Musik:** buat alat tambahan baru (Pad bebas, bernada Slendro, atau bernada Pelog) lengkap dengan foto opsional.
   - **Ekspor Arsip Rekaman Instrumen Ini (`.vltalat`):** menyimpan seluruh rekaman, daftar pad/metadata CSV, dan foto instrumen aktif menjadi satu berkas portabel lintas Windows dan macOS.
   - **Impor Paket Alat (`.vltalat`):** memasang paket alat dari komputer lain (nama duplikat otomatis diberi penomoran).
   - **Ekspor Rekaman Terakhir (`.wav`):** menyalin hasil perekaman langsung terakhir Anda ke lokasi pilihan.
   - **Ganti Foto Instrumen Ini / Kembalikan Foto Bawaan:** berlaku untuk instrumen bawaan maupun alat tambahan.
9. **Pintasan Papan Ketik:**
   - `A`–`Z` (termasuk `;`): mainkan pad/nada dan tahan untuk bunyi panjang.
   - `Panah atas/bawah`: geser oktaf pemetaan QWERTY.
   - `Ctrl+F` (Windows) atau `Cmd+F` (macOS): cari pad berdasarkan nama.
   - `Ctrl+Z` (Windows) atau `Cmd+Z` (macOS): urungkan sampai 30 perubahan pad, variasi, atau alat terakhir.
   - `Esc`: menutup jendela tur panduan.

## Sesi Excel (Untuk Tim Rekaman dan Pengarsipan)

1. Klik tombol **Sesi Excel**. Templat tersedia di folder `Sessions` pustaka (`TEMPLATE_SESI_SAMPLING.csv`).
2. Gunakan **Impor Excel** (`.xlsx` atau `.csv`), **+ Baris**, **+ Rekaman** (mendukung `.wav`, `.aif`, `.aiff`, `.flac` sekaligus), **Duplikat**, dan **Hapus**.
3. **Pratinjau Audio Langsung:** Pilih baris pada tabel, lalu klik **Putar** / **Henti** di sisi kanan bidang **BERKAS AUDIO** untuk mendengarkan rekaman murni tanpa efek instrumen dan tanpa menutup jendela Sesi Excel.
4. **Rapikan Bahasa:** Menstandarkan spasi, tanda baca, kapitalisasi kalimat deskripsi, serta istilah audio/karawitan baku (`Dynamic`, `Condenser`, `Shure SM58`, `ms`, `Hz`, `kHz`, `dB`, `pitet`, `Obyog`, `Ponoragan`) sambil menjaga perbedaan arsip (`KEMPUL`, `KETHUK`, `t = B`, `Slendro / Pelog`). Perubahan dapat dibatalkan kapan saja lewat tombol **Urungkan**.
5. **Menambah Rekaman Demo:** Isi kolom **INSTRUMEN** dengan `DEMO` dan tautkan berkas audionya; rekaman langsung tersedia dan dapat diputar di menu tombol **DEMO** seketika itu juga.
6. **Menambah Alat Musik Baru:** Tulis nama alat baru pada kolom **INSTRUMEN** (misalnya `Suling`, `Rebab`); alat otomatis muncul di tab **Lainnya**.
7. Perubahan tersimpan otomatis ke `SESI_TERAKHIR.csv` dan langsung memperbarui papan pad serta daftar Demo. Gunakan **Simpan Sebagai...** untuk mengekspor ke `.csv` atau `.xlsx`.

Jika folder `Documents` tidak dapat ditulisi (misalnya dibatasi OneDrive), data sesi dan rekaman otomatis disimpan di `%APPDATA%\VLT Sadalaras` (Windows) atau `~/Library/VLT Sadalaras` (macOS).

## Masalah Umum
- **Pad tidak bertambah setelah impor:** Pastikan kolom instrumen dan teknik terisi serta berkas audio ditemukan (tidak bertanda merah `! tidak ditemukan`). Teknik yang sama pada beberapa baris digabung menjadi variasi (`V1`, `V2`, ...) pada satu pad.
- **Plugin tidak muncul di DAW:** Lakukan rescan plugin; di Windows pastikan `Install_VST3.bat` dijalankan sebagai administrator.
- **Tidak ada suara:** Pastikan pad sudah terisi rekaman audio (terlihat bentuk gelombang mini dan tanda `1v`, `2v`, ...) atau tekan tombol **Muat Ulang**.
