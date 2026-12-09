# VLT Sadalaras: Pemasangan dan Penggunaan

Unduh versi terbaru di https://github.com/maulana1393/VLT-Sadalaras/releases/latest

## Windows 10 / 11 (64-bit)

**Cara termudah: pemasang**
1. Unduh `VLT-Sadalaras-Windows-Setup.exe`, klik dua kali.
2. Jika Windows menampilkan "Windows protected your PC": klik **More info**, lalu **Run anyway** (aplikasi belum bertanda tangan digital).
3. Ikuti langkah pemasang. Aplikasi mandiri dan plugin VST3 terpasang, dan rekaman, preset, serta templat sesi disalin ke `C:\ProgramData\VLT Sadalaras`.
4. Buka lewat menu Start: **VLT Sadalaras**.

**Tanpa memasang: zip portabel**
1. Unduh `VLT-Sadalaras-Windows-Portable.zip`, klik kanan, **Extract All**.
2. Jalankan `VLT Sadalaras.exe` dari folder hasil ekstrak.
3. Untuk plugin di DAW: klik kanan `Install_VST3.bat`, **Run as administrator**, lalu **Rescan plugins** di DAW.

## macOS 11 atau lebih baru (Intel dan Apple Silicon)

1. Unduh `VLT-Sadalaras-macOS-Universal.dmg`, klik dua kali.
2. Buka **Terminal** (Spotlight, ketik "Terminal"), lalu jalankan:

   ```bash
   bash "/Volumes/VLT Sadalaras/Install_Plugins_macOS.command"
   ```

   Skrip ini memasang aplikasi ke `/Applications`, plugin VST3 dan Audio Unit, serta menyalin rekaman ke `~/Documents/VLT Sadalaras`.
3. Jika macOS tetap menolak membuka aplikasi ("tidak dapat diverifikasi"), jalankan:

   ```bash
   xattr -cr "/Applications/VLT Sadalaras.app"
   open "/Applications/VLT Sadalaras.app"
   ```

   Atau: klik kanan aplikasi, **Buka**, lalu **Buka** lagi. Alternatif lain: **Pengaturan Sistem, Privasi & Keamanan, Tetap Buka**. Cukup sekali.
4. Di DAW, lakukan rescan plugin (Logic: otomatis; Ableton/Reaper: Rescan).

## Memakai aplikasi

1. Pilih **instrumen** (Kendang, Ketipung, Gong, Kethuk, Senggak, Slompret, Angklung, Bonang) dan **laras** (Slendro atau Pelog) untuk instrumen melodis.
2. Mainkan lewat klik pad, keyboard komputer, atau MIDI.
3. **Atur urutan pad:** tahan Shift lalu seret pad, atau Shift + panah kiri/kanan. Urutan tersimpan.
4. **Tambah rekaman:** seret file `.wav` (atau `.aif`, `.flac`) dari Explorer/Finder ke sebuah pad untuk menambahkannya sebagai variasi pad itu. Seret ke area kosong untuk membuat pad baru (satu file, satu pad).
5. **Klik kanan pad:** tambah rekaman, ubah nama pad, hapus pad, atau buat pad baru dari file. Pad nada (angka laras) hanya bisa dikosongkan, tidak bisa diganti nama.
6. **Tombol Rekaman...** di bagian atas: **Tambah alat musik** (nama, nama pad, foto opsional), tambah rekaman atau pad, ubah nama atau hapus alat tambahan, buka folder rekaman atau sesi, ganti folder pustaka.
7. **Alat tambahan:** alat baru muncul di tombol **Lainnya**. Pilih alatnya lewat kotak pilihan di atas foto. Foto alat disimpan di `Documents/VLT Sadalaras/Alat` (atau folder data aplikasi jika Documents tidak bisa ditulisi).
8. **Alat bernada:** saat menambah alat, pilih jenis "Alat bernada Slendro" (pad 1 2 3 5 6) atau "Pelog" (pad 1 sampai 7), atau pilih "Pad bebas" dan tulis nama pad sendiri.
9. **Ganti foto:** menu **Rekaman... > Ganti foto instrumen ini** berlaku untuk instrumen bawaan maupun alat tambahan. **Kembalikan foto bawaan** membatalkannya.
10. **Urungkan:** `Ctrl+Z` (Windows) atau `Cmd+Z` (Mac), atau menu Rekaman..., mengurungkan sampai 30 perubahan pad, alat, atau rekaman terakhir.
11. **Pesan singkat** muncul di atas papan pad setelah setiap perubahan. Pad kosong menampilkan tulisan "seret .wav". **Bantuan dan pintasan...** di menu Rekaman... merangkum semua ini.
12. **Paket alat:** **Rekaman... > Ekspor alat ini sebagai paket** menyimpan satu alat tambahan (foto, semua rekaman, daftar pad) menjadi satu berkas `.vltalat`. **Impor paket alat** memasangnya di komputer lain (Windows atau macOS). Bila nama alat sudah ada, paket diberi nama baru otomatis, misalnya "Rebab (2)". Impor bisa diurungkan.
13. **Gelombang mini:** setiap pad yang berisi rekaman menampilkan bentuk gelombang suaranya, jadi pad yang terisi langsung terlihat.
14. **Cari pad:** `Ctrl+F` (Windows) atau `Cmd+F` (Mac) membuka pencarian nama pad. Mengulang pencarian yang sama melompat ke pad cocok berikutnya.
15. Semua perubahan pad ikut tersimpan di sesi dan terbaca di Sesi Excel.

### Sesi Excel (untuk tim pencatat)
1. Klik **Sesi Excel**. Templat ada di folder `Sessions` pustaka (Windows: `C:\ProgramData\VLT Sadalaras\Sessions`, macOS: `~/Documents/VLT Sadalaras/Sessions`), berkas `TEMPLATE_SESI_SAMPLING.csv`.
2. **Import Excel** (.xlsx atau .csv), atau isi baris lewat **+ Baris**, **+ Rekaman** (pilih banyak file .wav sekaligus, tiap file jadi satu baris), **Duplikat**, **Hapus** (ada konfirmasi dan tombol **Urungkan**).
   **Menambah alat musik baru:** tulis nama alat apa pun di kolom INSTRUMEN (misalnya Suling, Rebab). Alat yang bukan bawaan masuk ke tombol instrumen **Lainnya**, dan tiap kombinasi alat + teknik menjadi satu pad.
3. Kolom **FILE AUDIO** boleh berisi nama berkas saja (misalnya `tak1.wav`), jalur relatif, atau jalur lengkap. Tanda merah **! tidak ditemukan** berarti berkas belum ketemu. Letakkan rekaman di folder `Recordings` atau `Samples` pada pustaka.
4. Teknik yang sama di beberapa baris menjadi **variasi (round robin)** pada satu pad, bukan pad baru.
5. Perubahan **tersimpan otomatis** (`SESI_TERAKHIR.csv`) dan dimuat saat aplikasi dibuka lagi. **Simpan Sbg...** menyimpan `.csv` atau `.xlsx`.

Jika `Documents` tidak bisa ditulisi (misalnya dikunci OneDrive), sesi disimpan di `%APPDATA%\VLT Sadalaras\Sessions` (Windows) atau `~/Library/VLT Sadalaras/Sessions` (macOS).

## Masalah umum
- **Pad tidak bertambah setelah impor:** pastikan nama instrumen dikenali dan berkas audio ditemukan (tanda merah). Teknik yang sama menjadi variasi, bukan pad baru.
- **Plugin tidak muncul di DAW:** rescan plugin; di Windows pastikan `Install_VST3.bat` dijalankan sebagai administrator.
- **Tidak ada suara:** pilih instrumen yang rekamannya ada di `Samples`.
