# VLT Sadalaras

Instrumen virtual dan perangkat pengarsipan rekaman musik tradisi lintas platform (Windows, macOS, Linux) berbasis JUCE 8 dengan rekaman asli (`.wav`, `.aif`, `.aiff`, `.flac`), **tanpa konversi 12-TET**, mendukung skala **3 oktaf Laras Slendro** dan **3 oktaf Laras Pelog**.

## Instrumen yang Didukung
- **Melodis (3 Oktaf Slendro / Pelog):** `Slompret`, `Angklung`, `Bonang`
- **Perkusi, Kolotomis, dan Vokal:** `Kendang`, `Ketipung`, `Gong` (dan Kempul), `Kenong` (dan Kethuk), `Senggak`
- **Alat Tambahan (`Lainnya`):** Tambah alat musik tradisi apa pun beserta pad, rekaman, dan fotonya, serta ekspor/impor sebagai paket `.vltalat`.

## Fitur Utama
- **Panduan Interaktif & Tooltip 100% Aktif:** Pop-up sambutan awal, tur panduan interaktif 8 langkah (tombol **Panduan**), tooltip pada seluruh tombol/kenop/kolom Sesi Excel, serta pop-up informasi singkat saat tombol diklik.
- **Pemutar Demo Terpadu (Audio & MIDI):** Memutar rekaman audio terpilih dari baris `DEMO` Sesi Excel, folder `Recordings/` (termasuk hasil **REKAM .WAV**), rekaman pad instrumen aktif, **Pratinjau Semua Pad Terisi**, pola Demo MIDI adaptif (dengan pengatur **Tempo 70 hingga 150 BPM** dan **Loop**), maupun berkas `.mid` eksternal.
- **Pembaruan Seketika (Live Reload):** Menambah pad (`+ Pad` atau seret berkas), mengganti/menghapus variasi (`V1`, `V2`, ...), merekam `.wav`, atau menyunting Sesi Excel langsung aktif tanpa perlu menutup dan membuka ulang aplikasi.
- **Editor Sesi Sampling (Excel `.xlsx` / `.csv`):** Mendukung impor/ekspor Excel & CSV, pratinjau audio langsung (**Putar / Henti**) pada baris terpilih, serta tombol **Rapikan Bahasa** yang menstandarkan ejaan dan istilah audio/karawitan tanpa merusak metadata arsip (dilengkapi tombol **Urungkan**).
- **Ekspor Rekaman & Arsip:** Ekspor arsip rekaman instrumen aktif (`.vltalat`), ekspor berkas rekaman demo terpilih, serta ekspor variasi audio individual.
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

Menjalankan uji otomatis headless:
```powershell
.\build\VLTSadalarasTests_artefacts\Release\VLTSadalarasTests.exe
```

### macOS (Universal Intel & Apple Silicon)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

### Linux
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```
