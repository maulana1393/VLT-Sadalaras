# VLT Sadalaras

Cross-platform JUCE 8 virtual instrument sampler untuk alat musik tradisi berbasis rekaman `.wav` asli, **tanpa 12-TET**, dengan skala **3 oktaf Laras Slendro** dan **3 oktaf Laras Pelog**.

## Instrumen yang Didukung
- **Melodis (3 Oktaf Slendro / Pelog)**: `Slompret`, `Angklung`, `Bonang`
- **Perkusi, Kolotomis & Vokal**: `Kendang`, `Ketipung`, `Gong`, `Kethuk`, `Senggak`

Setiap kali instrumen dipilih, tampilan utama otomatis menampilkan gambar instrumen yang aktif beserta keyboard/pad sesuai larasnya.

## Struktur Folder Rekaman (`.wav`), Ruang Variasi per Nada & Gambar Instrumen

Letakkan file rekaman `.wav` asli (diputar pada pitch rekaman murni, tanpa konversi 12-TET) ke ruang folder masing-masing nada:

```text
Samples/
  slendro/
    slompret/
      1_1/      -> semua variasi .wav untuk Oktaf 1 Nada 1 (V1, V2, V3, ...)
      1_2/      -> semua variasi .wav untuk Oktaf 1 Nada 2
      ...
      3_6/      -> semua variasi .wav untuk Oktaf 3 Nada 6 (total 15 folder nada)
    angklung/   -> 1_1/ .. 3_6/
    bonang/     -> 1_1/ .. 3_6/
    kendang/    -> dung/, tak/, dang/, tong/, ket/, dlang/ (tiap folder berisi variasi .wav)
    ketipung/   -> dung/, tak/, tong/, plak/
    gong/       -> gong_ageng/, gong_suwukan/, kempul/
    kethuk/     -> kethuk/, kempyang/
    senggak/    -> senggak_1/, senggak_2/, senggak_3/, senggak_4/
  pelog/
    slompret/   -> 1_1/ .. 1_7/, 2_1/ .. 2_7/, 3_1/ .. 3_7/ (total 21 folder nada)
    angklung/   -> 1_1/ .. 3_7/
    bonang/     -> 1_1/ .. 3_7/
    ...
  common/       -> opsional: fallback jika instrumen perkusi/senggak sama untuk Slendro & Pelog
```

### Variasi Bunyi per Nada (Round-Robin / Random / Pilih Manual)
- Cara 1 (Direkomendasikan): taruh beberapa file `.wav` langsung di dalam folder nada yang bersangkutan (misalnya `Samples/slendro/bonang/2_5/v1.wav`, `v2.wav`, `v3.wav`).
- Cara 2 (Alternatif datar): tambahkan akhiran `_v1`, `_v2`, `_v3` (atau `_rr1`, `_rr2`) di folder instrumen, misalnya `2_5_v1.wav`, `2_5_v2.wav`.
- Di UI plugin, panel **Ruang Variasi Bunyi per Nada** otomatis menampilkan tombol `V1`, `V2`, `V3`, ... milik nada yang sedang dipilih dan bisa diklik langsung untuk tes atau dipilih pada mode **Pilih Manual**.

### Velocity Layering (Pelan / Sedang / Keras)
Tambahkan kata kunci dinamika pada nama file `.wav` agar plugin otomatis memilih rekaman sesuai kekuatan pukul MIDI saat tombol **VEL. LAYER** aktif:
- **Pelan** (`velocity < 42%`): `_pelan`, `_soft`, `_p`, `_pp`, `_low` (contoh: `v1_pelan.wav`)
- **Sedang** (`42% - 78%`): `_sedang`, `_med`, `_medium`, `_mf`, `_mid` (contoh: `v1_sedang.wav`)
- **Keras** (`> 78%`): `_keras`, `_hard`, `_f`, `_ff`, `_high` (contoh: `v1_keras.wav`)

### Fitur Permainan & Ruang
- **Pitet / Mute**: meredam getaran nada sebelumnya secara halus (~18 ms, tanpa klik) saat nada baru dipukul, cocok untuk teknik *pitet* Bonang dan pukulan redam Kendang/Ketipung.
- **Reverb Ruang (Pendopo / Studio)**: knob `RUANG` (ukuran ruang) dan `REVERB` (kadar pantulan ruang).
- **Preset Manager**: menyimpan & memuat preset `.xml` di folder `Presets/` (dilengkapi 5 preset bawaan tradisi otomatis saat pertama kali dibuka).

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
