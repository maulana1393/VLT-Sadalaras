# Format Paket Alat `.vltalat` — v2

Paket alat adalah berkas **zip** berisi satu instrumen tambahan ("Lainnya")
beserta rekamannya, supaya perekam/pengembang bisa membagikan alat buatannya
dan orang lain mengimpornya ke VLT Sadalaras tanpa menjadi programmer.

## Isi paket

| Entri | Wajib | Keterangan |
|---|---|---|
| `manifest.xml` | ya (v2) | Metadata alat: nama, kategori, laras, kredit perekam, daftar pad |
| `alat.csv` | ya | Baris sesi per pad — kolom sama dengan `Sessions/TEMPLATE_SESI_SAMPLING.csv` |
| `rekaman/<n>_<nama>.wav` | opsional | Berkas audio yang dirujuk `wavPath` di `alat.csv` |
| `foto.<ext>` | opsional | Foto alat (png/jpg/jpeg) |

### `manifest.xml`

```xml
<VltAlatPackage version="2" name="Rebab" category="Alat Tambahan"
                laras="Non-Laras" recorder="Budi Santoso"
                notes="Rekaman 2026, mic dinamis"
                createdAt="2026-12-20 00:00:00">
  <Pad name="Dung" />
  <Pad name="Tak" />
  <Pad name="Pangsek" />
</VltAlatPackage>
```

Atribut:

- `version` — nomor format. Saat ini `2`; paket v1 (tanpa manifest) masih bisa diimpor.
- `name` — nama alat. **Wajib.** Bentrok dengan nama bawaan (Kendang, Slompret, ...) ditolak;
  bentrok dengan alat lain otomatis diberi nomor, mis. `Rebab (2)`.
- `category` — bebas, default `Alat Tambahan`.
- `laras` — `Slendro`, `Pelog`, atau `Non-Laras` (default).
- `recorder` — kredit perekam; disalin ke kolom `player` di CSV hasil impor.
- `notes` — catatan bebas.
- `<Pad>` — satu elemen per pad; dipakai bila `alat.csv` tidak ada, dan menjadi
  daftar pad yang ditampilkan di UI.

### `alat.csv`

Header kolom: `No,Instrumen,Laras,Motif/Ragam,Teknik/Artikulasi,Keterangan,Mic,Player,WavPath`
(sama persis dengan template sesi). `WavPath` menunjuk ke `rekaman/<n>_<nama>.wav`
di dalam paket; saat impor jalur ditulis ulang ke folder alat pengguna.

## Aturan impor

1. Berkas harus zip; minimal punya `manifest.xml` **atau** `alat.csv`, jika tidak
   maka "Berkas ini bukan paket alat VLT Sadalaras."
2. `version` di luar rentang 1..2 ditolak dengan pesan versi.
3. Nama alat divalidasi: tidak kosong, bukan `Demo`/`Lainnya`, bukan nama instrumen bawaan.
4. Nama duplikat → `Rebab (2)`, `(3)`, dst.
5. Semua entri diekstrak ke `Documents/VLT Sadalaras/Alat/paket/<slug-nama>/`
   dengan nama berkas yang telah dinormalkan (aman terhadap path traversal).

## Kompatibilitas

- Paket v1 (hanya `alat.csv` + `rekaman/*` + `foto.*`) tetap bisa diimpor.
- Paket v2 tanpa `alat.csv` dibangun dari daftar `<Pad>` di manifest.
- Ekspor selalu menulis `manifest.xml` **dan** `alat.csv` agar kompatibel dua arah.

## Uji

Tes headless `testAlatPackageRoundTrip` (di `Tests/SadalarasTests.cpp`) membuktikan
ekspor → impor mempertahankan nama alat, jumlah pad, dan kredensial; serta menolak
paket tanpa manifest/CSV dan paket dengan `version` di luar rentang.