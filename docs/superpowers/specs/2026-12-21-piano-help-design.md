# Piano Utama dan Pusat Bantuan — Rancangan

## Tujuan
Memudahkan pemakai baru menata rekaman lewat piano: piano menjadi tampilan awal yang sama untuk semua instrumen, audio dapat ditempatkan ke oktaf/nada yang dipilih, dan bantuan menjawab pertanyaan dengan langkah pendek.

## Keputusan
- Preferensi tampilan global (`keyboardLayout`) default ke piano 88; Pad tetap pilihan satu klik untuk semua instrumen.
- PIANO 88 tetap rentang A0–C8. Pergeseran dibatasi ke rentang yang aman bagi piano dan instrumen; jangan mengubah pitch audio secara diam-diam. Jika seluruh 88 nada tak dapat dipakai oleh bank tradisi yang ada, drop pada nada kosong harus membuat slot nada baru yang tersimpan sebagai metadata sesi, bukan mengubah nada slot lain.
- Onboarding awal ringkas dan bisa dilewati; pusat bantuan topik-terpilih (bukan chat bebas) dapat dibuka ulang dari Panduan. Jawaban menyorot kontrol terkait dan tidak mengunci alur.
- Bahasa Indonesia, palet/identitas VLT yang ada; shortcut/copy mencakup Windows, macOS, Linux.

## Bukan sasaran
Tidak mengubah pitch/stretch audio secara otomatis, tidak menghapus tampilan Pad atau data lama, tidak merombak panel efek/sesi di luar kebutuhan alur.

## Pendekatan
1. **Utama: piano 88 dengan drop target berdasarkan MIDI note, slot kosong dibuat eksplisit.** Mengikuti `PianoKeyboardGeometry` dan menjaga alur lintas instrumen; perlu model sesi untuk slot custom yang aman.
2. Pemetaan nada hanya pada slot laras/pad yang sudah ada. Lebih kecil risikonya, tetapi tidak memenuhi kebutuhan menaruh audio pada oktaf pilihan saat tuts kosong.
3. Otomatis transposisi audio untuk menyesuaikan slot. Ditolak: dapat mengubah karakter rekaman tradisi tanpa persetujuan.

## Rincian rancangan
- Tampilan awal disimpan global dan default Piano 88; kontrol pilihan mode tidak bersiklus tiga mode membingungkan. Piano/Pad langsung memilih; TUTS bisa tetap tersedia sebagai mode lanjutan bila dibutuhkan.
- Geser rentang piano dengan tombol oktaf jelas, batas MIDI A0–C8 dan batas dukungan mapping bank; status batas terlihat/nonaktif. Perubahan rentang tampilan tidak menggeser mapping MIDI tersimpan.
- Drop audio ke tuts kosong membuat mapping custom ke MIDI note persis; drop ke tuts terisi menambah variasi. Sesi lama harus tetap terbaca dan undo tetap bekerja. Untuk instrumen laras tradisi, mapping custom dibedakan jelas dari derajat Slendro/Pelog; tanpa resampling.
- Bantuan: pembuka 3 aksi (Mulai, Tanya, Lewati); topik berlabel tindakan; jawaban singkat dengan target UI dan satu tindakan lanjutan. Jangan tampilkan toast tambahan bertumpuk. Tur lama bisa dibuka manual, direvisi agar tidak memulai dari pad.
- Simpan pilihan tampilan global, status onboarding, serta pilihan Q&A sesuai pola app settings sedia ada.

## Berkas kemungkinan terdampak
`Source/PluginEditor.cpp/.h` (preferensi, tombol, onboarding/help), `Source/LarasKeyboard.cpp/.h` (drop hit-test/render/range), `Source/PluginProcessor.cpp/.h` dan model session/loader (custom MIDI mapping dan undo/serialize), `Tests/SadalarasTests.cpp`, `README.md`, `PANDUAN.md`, `DESIGN.md`.

## Verifikasi penerimaan
- Build + suite headless Windows; uji drop ke tuts hitam/putih terisi/kosong, variasi, undo, reload dan penyimpanan sesi.
- Preferensi piano/Pad global tetap pada pergantian instrumen dan setelah restart.
- Batas oktaf tidak wrap/keluar A0–C8; tuts yang kosong menampilkan target yang tepat.
- Help choices dapat dibuka/dismiss, tiap jawaban mengarah ke target yang benar, shortcut tidak bentrok dengan host DAW.
- Perubahan dokumen/copy konsisten; bedakan bukti Windows dari macOS/Linux yang hanya bisa dipastikan CI.
