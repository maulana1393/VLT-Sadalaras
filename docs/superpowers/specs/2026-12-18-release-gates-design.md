# Desain: Gate Packaging dan Checksum Rilis

## Maksud

Membuat pipeline rilis Windows, macOS, dan Linux gagal dengan jelas ketika paket yang dijanjikan tidak berhasil dibuat, serta memastikan checksum yang diterbitkan cocok dengan artefak final. Tujuannya agar pengguna hanya menerima paket yang benar-benar dibuat dan dapat diverifikasi.

## Tujuan

- Installer Windows wajib dibuat pada job Windows; tidak ada fallback diam-diam ke ZIP saja.
- Paket Linux hanya mencantumkan Standalone/LV2 yang benar-benar dihasilkan; struktur LV2 harus sesuai hasil JUCE dan panduan instalasinya.
- Checksum dihitung setelah seluruh transformasi artefak selesai, termasuk signing/notarization yang dikonfigurasi.
- Manifest rilis per platform mencantumkan semua paket yang diunggah untuk platform tersebut.
- CI memverifikasi checksum dan memeriksa keberadaan/ukuran artefak sebelum upload.

## Bukan tujuan

- Menambahkan code signing atau notarization wajib; jalur sertifikat belum tersedia.
- Mengubah audio engine, fitur produk, atau UI.
- Mengklaim uji DAW nyata lewat CI build saja.
- Menambahkan format paket Linux baru seperti Flatpak/AppImage pada fase ini.

## Pendekatan yang dipertimbangkan

1. **Fail-fast pada artefak yang dijanjikan (dipilih):** pertahankan format rilis sekarang, tetapi wajibkan alat packaging yang diperlukan, validasi isi paket, lalu buat checksum di akhir. Perubahan paling kecil dan mencegah rilis parsial terlihat sukses.
2. **Ganti seluruh format distribusi:** misalnya Windows/MSIX dan Linux AppImage/Flatpak. Ditolak untuk fase ini karena menambah sistem packaging baru sebelum pipeline dasar terbukti.
3. **Biarkan packaging opsional dan hanya beri peringatan:** ditolak karena dapat mengunggah hasil yang tidak lengkap tanpa kegagalan yang jelas.

## Rancangan

- Windows: CI memasang/menemukan Inno Setup secara eksplisit, memanggil compiler secara wajib, memastikan Setup EXE dan portable ZIP ada serta tidak kosong, kemudian membuat manifest SHA-256 dari paket final.
- Linux: langkah package menguji path Standalone dan LV2 sebelum mengarsipkan. Bila LV2 memang tidak dihasilkan, pipeline harus gagal atau paket/dokumentasi secara eksplisit menyebut hanya Standalone; tidak boleh mengklaim LV2 tersedia. Uji isi archive untuk menjaga struktur distribusi tetap konsisten.
- macOS: penyelesaian signing/notarization dijalankan sebelum checksum; jika signing tidak dikonfigurasi, checksum dihitung pada DMG final unsigned. Validasi keberadaan DMG dan cocokkan manifest sebelum upload.
- Ketiga runner memverifikasi manifest/checksum lokal, lalu hanya mengunggah daftar artefak yang dimaksud, bukan wildcard seluruh isi `dist/`.
- Release job memeriksa tidak ada nama file yang bentrok saat menggabungkan artefak platform.

## Risiko dan batasan

- Ketersediaan Inno Setup dari runner harus dibuat deterministik agar workflow tidak bergantung pada instalasi image yang kebetulan ada.
- Nama direktori LV2 dapat berbeda antar-generator; implementasi harus mengikuti artefak build, bukan mengasumsikan nama bundle.
- Validasi CI tidak menggantikan instalasi bersih, pemeriksaan Gatekeeper/SmartScreen, atau uji DAW pada OS nyata.

## Persetujuan implementasi

Belum disetujui. Setelah disetujui, implementasi dibatasi pada workflow, skrip packaging, dan instruksi distribusi terkait; verifikasi dilakukan lewat PowerShell/build Windows lokal dan CI runner untuk macOS/Linux.
