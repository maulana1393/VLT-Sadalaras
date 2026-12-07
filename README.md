# VLT Sadalaras

Cross-platform JUCE 8 virtual instrument sampler untuk alat musik tradisi berbasis rekaman `.wav` asli, **tanpa 12-TET**, dengan skala **3 oktaf Laras Slendro** dan **3 oktaf Laras Pelog**.

## Instrumen yang Didukung
- **Melodis (3 Oktaf Slendro / Pelog)**: `Slompret`, `Angklung`, `Bonang`
- **Perkusi, Kolotomis & Vokal**: `Kendang`, `Ketipung`, `Gong`, `Kethuk`, `Senggak`

Setiap kali instrumen dipilih, tampilan utama otomatis menampilkan gambar instrumen yang aktif beserta keyboard/pad sesuai larasnya.

## Struktur Folder Rekaman (`.wav`) & Gambar Instrumen

Letakkan file rekaman `.wav` asli (diputar pada pitch rekaman murni, tanpa konversi 12-TET) ke folder berikut:

```text
Samples/
  slendro/
    slompret/   -> 1_1.wav, 1_2.wav, 1_3.wav, 1_5.wav, 1_6.wav (Oktaf 1)
                   2_1.wav .. 2_6.wav (Oktaf 2), 3_1.wav .. 3_6.wav (Oktaf 3)
    angklung/
    bonang/
    kendang/    -> contoh: dung_v1.wav, dung_v2.wav, tak_v1.wav, dang_v1.wav
    ketipung/
    gong/
    kethuk/
    senggak/
  pelog/
    slompret/   -> 1_1.wav .. 1_7.wav (Oktaf 1)
                   2_1.wav .. 2_7.wav (Oktaf 2), 3_1.wav .. 3_7.wav (Oktaf 3)
    angklung/
    bonang/
    ...
  common/       -> opsional: fallback jika instrumen perkusi/senggak sama untuk Slendro & Pelog
```

### Variasi Bunyi (Round-Robin / Random)
Tambahkan akhiran `_v1`, `_v2`, `_v3` (atau `_rr1`, `_rr2`) pada nama file untuk beberapa variasi bunyi pada nada/pukulan yang sama, misalnya:
- `2_5_v1.wav`, `2_5_v2.wav`, `2_5_v3.wav`
- `dung_v1.wav`, `dung_v2.wav`

### Gambar Instrumen
Letakkan gambar `.png` atau `.jpg` di `Assets/images/` dengan nama:
- `kendang.png`, `slompret.png`, `gong.png`, `kethuk.png`, `angklung.png`, `bonang.png`, `ketipung.png`, `senggak.png`

Jika file gambar belum ada, plugin menampilkan ilustrasi vektor bawaan untuk setiap instrumen.

## Build Cross-Platform

### Windows (Visual Studio 2022 / Build Tools)
```powershell
cmake -B build
cmake --build build --config Release --parallel
```
Hasil build ada di `build\VLTSadalaras_artefacts\Release\`:
- `VST3\VLT Sadalaras.vst3`
- `Standalone\VLT Sadalaras.exe`

### macOS
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

### Linux
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```
