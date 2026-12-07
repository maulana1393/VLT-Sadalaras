# DESIGN.md - VLT Sadalaras

## Identity & Purpose
- **Product**: VLT Sadalaras (Cross-Platform Traditional Instrument WAV Sampler, 3 Octaves Slendro & Pelog, Non-12-TET).
- **Audience**: Musisi tradisi, komposer kontemporer, produser DAW, dan pelajar gamelan/karawitan.
- **Mood**: Hangat, fungsional, terinspirasi perangkat audio studio gelap dengan aksen perunggu/emas gamelan.
- **Dial**: `ENERGY 2 / RHYTHM 2 / MOTION 1`
  - `ENERGY 2`: Tampilan instrumen aktif menjadi titik fokus utama tanpa efek neon atau dekorasi berlebih.
  - `RHYTHM 2`: Pembagian ruang yang jelas sesuai alur kerja (Header + Selector Instrumen -> Panggung Visual & Kontrol -> Ruang Variasi per Nada -> Keyboard Laras).
  - `MOTION 1`: Respons langsung pada tombol, knob, dan tuts tanpa animasi dekoratif yang mengganggu latensi audio.

## Palette (`Source/SadalarasPalette.h`)
- **Base Neutrals**: Charcoal `#16181D` (canvas), Slate `#20242C` (card surface), Hairline `#2E3440` (border). Alasan: mengurangi silau di studio/panggung gelap dan menjaga fokus pada foto instrumen.
- **Text**: Off-white `#ECEFF4` (primary), Silver `#B3BDC9` (muted, kontras > 7:1 di atas `#1C2028` dan `#20242C`, memenuhi WCAG AA).
- **Primary Accent**: Warm Bronze/Amber `#E59A3C` (aktif pada instrumen terpilih, laras aktif, arc knob, dan tuts ditekan). Alasan: merujuk warna logam perunggu/kuningan gamelan sekaligus memberi penanda status yang tegas.
- **Error Accent**: Soft Coral `#E06C75` (khusus status gagal muat `.wav`).

## Typography & Layout Reasons (R-31)
- **Typography**: Sans-serif sistem bawaan JUCE dengan skala tegas (20px judul, 15px nama instrumen, 11px label kontrol, 16px angka laras). Alasan: tajam di Windows, macOS, dan Linux tanpa ketergantungan font eksternal.
- **Single-Instrument View**: Menampilkan 1 instrumen aktif dengan visual/foto instrumen di sisi kiri agar pemain langsung mengenali instrumen yang sedang dimainkan.
- **Variation Panel**: Ditempatkan tepat di atas keyboard laras sehingga setiap klik nada langsung menampilkan slot variasi bunyi (`V1`, `V2`, ...) milik nada tersebut.
- **Laras Keyboard**: Tuts dipetakan khusus 15 nada Slendro atau 21 nada Pelog (3 oktaf) atau pad perkusi, bukan piano 12-TET, karena instrumen ini murni mengikuti rekaman laras tradisi.
