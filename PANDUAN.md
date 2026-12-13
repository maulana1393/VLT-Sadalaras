# VLT Sadalaras: Panduan Pemasangan dan Penggunaan

Unduh versi terbaru di https://github.com/maulana1393/VLT-Sadalaras/releases/latest

## Windows 10 / 11 (64-bit)

**Cara termudah: pemasang (installer)**
1. Unduh `VLT-Sadalaras-Windows-Setup.exe`, lalu klik dua kali.
2. Jika Windows menampilkan "Windows protected your PC": klik **More info**, lalu **Run anyway** (aplikasi belum bertanda tangan digital).
3. Ikuti langkah pemasang. Aplikasi mandiri dan plugin VST3 terpasang, serta berkas rekaman, preset, dan templat sesi disalin ke `C:\ProgramData\VLT Sadalaras`.
4. Buka lewat menu Start: **VLT Sadalaras**.

**Tanpa memasang: paket portabel (.zip)**
1. Unduh `VLT-Sadalaras-Windows-Portable.zip`, klik kanan, lalu pilih **Extract All**.
2. Jalankan `VLT Sadalaras.exe` dari folder hasil ekstrak.
3. Untuk plugin di DAW: klik kanan `Install_VST3.bat`, pilih **Run as administrator**, lalu jalankan **Rescan plugins** di DAW Anda.

## macOS 11 atau Lebih Baru (Intel dan Apple Silicon)

1. Unduh `VLT-Sadalaras-macOS-Universal.dmg`, lalu klik dua kali.
2. Buka **Terminal** (Spotlight, ketik "Terminal"), lalu jalankan:

   ```bash
   bash "/Volumes/VLT Sadalaras/Install_Plugins_macOS.command"
   ```

   Skrip ini memasang aplikasi ke `/Applications`, plugin VST3 dan Audio Unit, serta menyalin pustaka rekaman ke `~/Documents/VLT Sadalaras`.
3. Jika macOS menolak membuka aplikasi ("tidak dapat diverifikasi"), jalankan:

   ```bash
   xattr -cr "/Applications/VLT Sadalaras.app"
   open "/Applications/VLT Sadalaras.app"
   ```

   Atau klik kanan aplikasi, pilih **Buka**, lalu **Buka** lagi. Alternatif lain: **Pengaturan Sistem, Privasi & Keamanan, Tetap Buka** (cukup dilakukan sekali).
4. Di DAW, lakukan pemindaian ulang plugin (Logic: otomatis; Ableton/Reaper: Rescan).

## Panduan Cepat Memakai Aplikasi

1. **Sambutan Awal dan Tur Interaktif:** Saat pertama kali dibuka, VLT Sadalaras menampilkan pop-up sambutan dan **Tur Panduan Interaktif 8 Langkah** yang menyorot langsung setiap bagian layar. Anda dapat membukanya kembali kapan saja lewat tombol **Panduan** di kanan atas, serta mengarahkan kursor ke tombol atau kenop mana pun untuk membaca tooltip fungsinya.
2. **Pilih Instrumen dan Laras:** Pilih instrumen bawaan (**Kendang**, **Slompret**, **Gong**, **Kenong** / Kethuk, **Angklung**, **Bonang**, **Ketipung**, **Senggak**) atau **Lainnya** (untuk alat musik tambahan), lalu pilih laras **SLENDRO** atau **PELOG** untuk instrumen melodis.
3. **Mainkan Instrumen:** Klik pad, tekan tombol huruf `A` sampai `Z` pada papan ketik komputer, atau gunakan controller MIDI. Pad ikut menyala secara langsung saat Demo atau MIDI berbunyi.
4. **Pemutar Demo (Rekaman Audio dan MIDI):**
   - Klik tombol panah (**v**) di samping tombol **DEMO** untuk memilih sumber Demo:
     - **Rekaman Demo (Sesi Excel):** seluruh berkas audio yang dimasukkan pada baris ber-instrumen `DEMO`.
     - **Rekaman Tersimpan (`Recordings`):** seluruh rekaman audio di folder `Recordings`, termasuk hasil tombol **REKAM .WAV** yang baru saja selesai (langsung muncul tanpa menutup aplikasi).
     - **Rekaman Pad Instrumen Aktif:** memutar langsung berkas audio dari salah satu pad instrumen aktif.
     - **Pratinjau Semua Pad Terisi:** memutar berurutan seluruh pad terisi pada instrumen aktif.
     - **Pola Demo MIDI Bawaan** (dengan pilihan **Tempo 70 hingga 150 BPM**) atau **Muat Berkas MIDI (`.mid`)**.
   - Pilih **Pilih dan Tambahkan Berkas Audio Demo...** untuk langsung menambahkan sekaligus memutar berkas `.wav`, `.aif`, `.aiff`, atau `.flac`.
   - Pilih **Simpan / Ekspor Rekaman Demo Terpilih...** untuk menyalin berkas rekaman demo ke lokasi tujuan lain.
5. **Tambah Pad dan Variasi Secara Seketika:**
   - Klik tombol **+ Pad** di panel Ruang Variasi, atau seret berkas audio (`.wav`, `.aif`, `.aiff`, `.flac`) ke area kosong papan pad untuk langsung membuat pad baru (tanpa perlu menutup dan membuka ulang aplikasi).
   - Seret berkas audio ke pad yang sudah ada untuk menambahkannya sebagai variasi (`V1`, `V2`, ...).
   - **Klik kanan tombol variasi (`V1`, `V2`, ...):** putar variasi, ganti berkas audio variasi, ekspor berkas audio variasi, hapus variasi dari sesi (metadata arsip tetap aman bila merupakan variasi terakhir), atau buka lokasi berkas di folder.
   - **Klik kanan pad:** tambah rekaman, ubah nama pad, kosongkan atau hapus pad, atau buat pad baru.
6. **Atur Urutan Pad:** Tahan `Shift` lalu seret pad, gunakan `Shift` + panah kiri/kanan, atau aktifkan tombol **Susun Pad**. Urutan tersimpan otomatis dan ikut tersimpan pada preset instrumen aktif.
7. **Menu Rekaman... dan Ekspor Arsip:**
   - **Tambah Alat Musik:** buat alat tambahan baru (Pad bebas, bernada Slendro, atau bernada Pelog) lengkap dengan foto opsional.
   - **Ekspor Arsip Rekaman Instrumen Ini (`.vltalat`):** menyimpan seluruh rekaman, daftar pad/metadata CSV, dan foto instrumen aktif menjadi satu berkas portabel lintas Windows dan macOS.
   - **Impor Paket Alat (`.vltalat`):** memasang paket alat dari komputer lain (nama duplikat otomatis diberi penomoran).
   - **Ekspor Rekaman Terakhir (`.wav`):** menyalin hasil perekaman langsung terakhir Anda ke lokasi pilihan.
   - **Ganti Foto Instrumen Ini / Kembalikan Foto Bawaan:** berlaku untuk instrumen bawaan maupun alat tambahan.
8. **Pintasan Papan Ketik:**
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
