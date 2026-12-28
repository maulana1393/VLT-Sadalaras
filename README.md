# VLT Sadalaras

Instrumen virtual dan perangkat pengarsipan rekaman musik tradisi lintas platform (Windows, macOS, Linux) berbasis JUCE 8 dengan rekaman asli (`.wav`, `.aif`, `.aiff`, `.flac`), **tanpa konversi 12-TET**, mendukung skala **3 oktaf Laras Slendro** dan **3 oktaf Laras Pelog**.

## Mulai untuk Pemakai Baru

1. **Buka aplikasinya.** Di Windows jalankan `VLT Sadalaras.exe`, di macOS buka `VLT-Sadalaras.app`. Bila memakai DAW, muat plugin VST3/AU dari daftar plugin.
2. **Pilih alat.** Klik salah satu alat di daftar kiri. Foto, pad, dan rekamannya langsung tampil.
3. **Bunyikan.** Klik pad, tekan huruf pada papan ketik, atau mainkan alat MIDI. Bunyi berhenti saat tombol dilepas.
4. **Atur bunyi.** Tab **SUARA & NADA** berisi AWAL SAMPEL dan cara putar. Tab **EFEK & RUANG** berisi penyetara, kehangatan, pan, dan gaung.
5. **Ubah tampilan.** Tombol **Tampilan** berganti PAD, TUTS, PIANO 88, lalu kembali ke PAD.
6. **Susun urutan.** Aktifkan **Susun Pad**, lalu seret pad atau tuts. Keliru? Tekan `Ctrl+Z` (Windows) atau `Cmd+Z` (macOS).
7. **Butuh bantuan.** Tombol **Panduan** di kanan atas membuka panduan langkah cepat, tur lengkap, dan daftar pintasan. Arahkan kursor ke tombol mana pun untuk membaca penjelasan singkat.

Semua setelan tersimpan otomatis. Tidak ada tombol Simpan yang perlu ditekan.

### Arti Warna pada Tampilan TUTS dan PIANO 88

| Warna | Arti |
| --- | --- |
| **Kuning** | Oktaf 1: pad variasi (pukulan/nada utama). |
| **Putih** | Oktaf 2: pad artikulasi (pukulan lanjutan, hiasan, atau penutup). |
| **Abu-abu** | Belum ada rekaman pada nada itu. |

Keterangan warna ini selalu tampil di baris legenda bawah keyboard, jadi tidak perlu dihafal.

### Acuan Nada A4

Setiap tuts menampilkan nama nada dan frekuensinya. Frekuensi dihitung dari acuan **A4** yang bisa dipilih pada daftar di baris keyboard (baku **440 Hz**). Tampilan frekuensi hanya sebagai rujukan; rekaman tetap diputar apa adanya tanpa konversi nada.

## Instrumen yang Didukung
- **Melodis (3 Oktaf Slendro / Pelog):** `Slompret`, `Angklung`, `Bonang`
- **Perkusi, Kolotomis, dan Vokal:** `Kendang`, `Ketipung`, `Gong` (dan Kempul), `Kenong` (dan Kethuk), `Senggak`
- **Alat Tambahan (`Lainnya`):** Tambah alat musik tradisi apa pun beserta pad, rekaman, dan fotonya, serta ekspor/impor sebagai paket `.vltalat`.

## Fitur Utama
- **Panduan Interaktif & Tooltip 100% Aktif:** Pop-up sambutan awal, tur panduan interaktif 14 langkah (tombol **Panduan**), pop-up pertama kali untuk fitur baru (TUTS, PIANO 88, Awal Sampel, Demo Cepat, Susun Pad, menu pad, Sinkron Tempo), tooltip pada seluruh tombol/kenop/kolom Sesi Excel, serta pop-up informasi singkat saat tombol diklik.
- **Papan Pad + Tampilan TUTS & PIANO 88:** Tombol **Tampilan** berganti siklus **PAD → TUTS → PIANO 88 → PAD**. TUTS menampilkan satu tuts per pad/nada; **PIANO 88** menampilkan piano lengkap A0–C8 dengan tuts berwarna sesuai kategori dan tuts abu-abu untuk nada kosong. Warna kuning = oktaf variasi, putih = oktaf artikulasi, disertai legenda yang selalu tampil. Setiap tuts juga menampilkan nama nada dan frekuensi mengikuti acuan A4 (baku 440 Hz, bisa diganti 438–446 Hz). Pemetaan QWERTY dapat ditahan untuk nada panjang, `Panah atas/bawah` menggeser oktaf QWERTY, dan indikator nada MIDI aktif tampil di baris keyboard.
- **Sinkron Tempo DAW (VST3/AU):** VLT Sadalaras membaca BPM, posisi bar/beat, dan status transport dari host. Pola Demo MIDI mengikuti tempo DAW dan terkunci ke grid bar, mulai/berhenti mengikuti tombol Play/Stop DAW. Saat dipakai sendiri dipakai **Tempo Internal** (label status di baris keyboard menunjukkan `DAW x BPM • TERSINKRON` atau `Tempo Internal x BPM`). Sinkron dapat dilepas lewat menu Demo.
- **Rekaman WAV Ikut Tempo (Hybrid):** Rekaman yang namanya bertag tempo (mis. `rebab_120bpm.wav`) atau BPM-nya diatur manual lewat klik kanan pad ikut menyesuaikan ke BPM DAW/efektif. Rekaman ritmis memakai **Varispeed** (nada ikut bergeser), rekaman melodi memakai **Jaga Nada / WSOLA** (durasi mengikuti tempo, nada tetap). Rekaman hasil tombol **REKAM .WAV** otomatis diberi tag BPM pada namanya.
- **Susun Ulang Pad:** Geser pad atau tuts dengan tombol **Susun Pad**, `Shift` + seret, atau `Shift` + panah kiri/kanan, pada tampilan PAD, TUTS, maupun PIANO 88; pad lain ikut bergeser, nomor MIDI pad ritmis mengikuti posisi, nomor MIDI instrumen melodis tetap menempel pada nada. Bisa diurungkan dengan `Ctrl+Z` / `Cmd+Z` dan tersimpan otomatis.
- **Awal Sampel & Cara Putar Klasik/One-Shot:** Geser AWAL SAMPEL (0–1000 ms) untuk melewati bagian awal rekaman, langsung berlaku tanpa memuat ulang. Pilihan cara putar: **Otomatis** (perkusi/kolotomis/vokal diputar One-Shot, melodis Klasik), **Klasik** (berhenti mengikuti pelepasan tuts), atau **One-Shot** (diputar penuh sampai rekaman habis). Berlaku global, bisa diatur khusus per pad lewat klik kanan pad, dan pad khusus ditandai di bawah slider dengan tombol **Ikuti Global** untuk kembali.
- **Pemutar Demo Terpadu (Audio & MIDI):** Memutar rekaman audio terpilih dari baris `DEMO` Sesi Excel, folder `Recordings/` (termasuk hasil **REKAM .WAV**), rekaman pad instrumen aktif, **Pratinjau Semua Pad Terisi**, pola Demo MIDI adaptif (mengikuti BPM DAW atau **Tempo Internal** dengan pilihan cepat 70–150 BPM, rentang penuh 20–300 BPM, dan **Loop**), maupun berkas `.mid` eksternal. Menu **Demo Cepat** menyediakan **Putar Rekaman Acak** (tanpa mengulang sampai semua kandidat habis), **Acak + Loop**, pemilihan **Sumber Acak**, dan **Putar Rekaman Pilihan Sendiri**.
- **Pembaruan Seketika (Live Reload):** Menambah pad (`+ Pad` atau seret berkas), mengganti/menghapus variasi (`V1`, `V2`, ...), merekam `.wav`, atau menyunting Sesi Excel langsung aktif tanpa perlu menutup dan membuka ulang aplikasi.
- **Editor Sesi Sampling (Excel `.xlsx` / `.csv`):** Mendukung impor/ekspor Excel & CSV, pratinjau audio langsung (**Putar / Henti**) pada baris terpilih, serta tombol **Rapikan Bahasa** yang menstandarkan ejaan dan istilah audio/karawitan tanpa merusak metadata arsip (dilengkapi tombol **Urungkan**).
- **Ekspor Rekaman & Arsip:** Ekspor arsip rekaman instrumen aktif (`.vltalat`), ekspor berkas rekaman demo terpilih (WAV ditulis ulang dengan chunk tempo ACID agar DAW mengenali BPM-nya), ekspor **Pola Demo MIDI + Tempo Map** (`.mid`), serta ekspor variasi audio individual.
- **Pengolahan Studio:** Variasi round-robin/acak/manual, Velocity Layer (Pelan/Sedang/Keras), Pitet (redam halus ~18 ms), Fine Pitch, Ombak Detune, Warna Nada, amplop ADSR, EQ 3-Band, Kehangatan Analog, Pan Stereo, Reverb Pendopo, dan perekam langsung `.wav` 24-bit stereo.

## Struktur Folder Rekaman (`Samples/`)

```text
Samples/
  slendro/
    slompret/   -> 1_1/ .. 3_6/ (15 folder nada)
    angklung/   -> 1_1/ .. 3_6/
    bonang/     -> 1_1/ .. 3_6/
  pelog/
    slompret/   -> 1_1/ .. 3_7/ (21 folder nada)
    angklung/   -> 1_1/ .. 3_7/
    bonang/     -> 1_1/ .. 3_7/
  common/
    kendang/    -> dung/, tak/, dang/, tong/, ket/, dlang/
    ketipung/   -> dung/, tak/, tong/, plak/
    gong/       -> gong_ageng/, gong_suwukan/, kempul/
    kenong/     -> kenong/, kethuk/, kempyang/
    senggak/    -> senggak_1/ .. senggak_4/
```

Format audio yang didukung di seluruh folder, papan pad, Sesi Excel, dan Pemutar Demo: `.wav`, `.aif`, `.aiff`, dan `.flac`.

## Build Cross-Platform

### Windows (Visual Studio 2022 / Build Tools)
```powershell
cmake -B build
cmake --build build --config Release --parallel
```
Hasil build berada di `build\VLTSadalaras_artefacts\Release\`:
- `VST3\VLT Sadalaras.vst3`
- `Standalone\VLT Sadalaras.exe`

Menjalankan uji otomatis headless (aktifkan `-DVLT_BUILD_TESTS=ON` saat configure):
```powershell
cmake -B build -DVLT_BUILD_TESTS=ON
cmake --build build --config Release --parallel
.\build\VLTSadalarasTests_artefacts\Release\VLTSadalarasTests.exe
```

### macOS (Universal Intel & Apple Silicon)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DVLT_BUILD_TESTS=ON
cmake --build build --config Release --parallel
./build/VLTSadalarasTests_artefacts/Release/VLTSadalarasTests
```

Membuat paket DMG langsung di Mac (Universal Binary `arm64;x86_64` + tes headless + DMG):
```bash
bash "For Mac Os/Build_macOS_DMG.command"
```
Skrip tersebut membuat `dist/VLT-Sadalaras-macOS-Universal.dmg` lalu menyalinnya ke `For Mac Os/`. DMG berisi `VLT Sadalaras.app`, `VLT Sadalaras.vst3`, `VLT Sadalaras.component` (AU), dan `Install_Plugins_macOS.command` yang dapat diklik dua kali. `Samples`, `Assets`, `Presets`, dan `Sessions` tertanam di `Contents/Resources` pada ketiga bundle sehingga aplikasi dan plugin langsung siap pakai; plugin mencari pustaka lewat path modulnya sendiri (`dladdr`) lalu `~/Documents/VLT Sadalaras` dan cadangan `~/Library/Application Support/VLT Sadalaras`. Aplikasi Standalone memakai `Source/StandaloneApp.cpp` yang mengaktifkan semua MIDI input otomatis saat dibuka. Codesign memakai ad-hoc bila `VLT_SIGN_IDENTITY` tidak disetel (bukan Developer ID); notarisasi opsional lewat `VLT_NOTARY_PROFILE`.

### Linux
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DVLT_BUILD_TESTS=ON
cmake --build build --config Release --parallel
./build/VLTSadalarasTests_artefacts/Release/VLTSadalarasTests
```

Rilis Linux tersedia sebagai paket portabel `VLT-Sadalaras-Linux-x86_64.tar.gz` yang berisi aplikasi Standalone, plugin LV2 dan VST3, pustaka sampel, preset, dan templat sesi. Ekstrak arsipnya lalu jalankan `bash install.sh` untuk memasang semuanya ke folder pengguna (tanpa sudo). Checksum SHA-256 diterbitkan bersama paket dalam `SHA256SUMS-Linux.txt`.

Workflow CI (`.github/workflows/build.yml`) mengompilasi dan menjalankan `VLTSadalarasTests` di Windows, macOS, dan Linux, lalu membangun paket DMG (macOS) serta installer/portable ZIP (Windows).
