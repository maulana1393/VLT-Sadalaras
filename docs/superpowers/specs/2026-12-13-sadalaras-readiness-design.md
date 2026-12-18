# Desain Pembenahan & Kesiapan Operasional VLT Sadalaras

Tanggal: 2026-12-13
Proyek: `D:\VLT Sadalaras` (JUCE 8 / C++17, Windows & macOS)

## 1. Tujuan dan Konteks
VLT Sadalaras saat ini digunakan secara internal oleh **tim rekaman dan tim pengarsipan gamelan/musik tradisi**, dengan rencana pemanfaatan lebih luas oleh khalayak umum di masa depan. Target rilis ini adalah memastikan aplikasi benar-benar siap digunakan, stabil di Windows dan macOS, memiliki panduan pemakaian yang langsung bisa dimanfaatkan sebelum digunakan, menggunakan bahasa Indonesia baku yang profesional, serta memastikan rekaman yang sudah diinput dapat langsung dipilih dan diputar melalui fitur Demo.

## 2. Sasaran, Non-Sasaran, dan Anti-Sasaran

### Sasaran (Goals)
1. **Seluruh kontrol memiliki panduan yang berfungsi:** Tooltip aktif di seluruh tombol, kenop, daftar pilihan, meter, dan kolom Sesi Excel; ditambah tombol **Panduan** di header dan tur interaktif langkah demi langkah yang menyorot langsung area antarmuka.
2. **Pemutar Demo memainkan rekaman yang dipilih:** Pengguna dapat memilih dan memutar rekaman audio yang sudah diinput (dari baris `DEMO` di Sesi Excel, folder `Recordings/`, rekaman pada pad instrumen aktif, atau berkas audio langsung), pratinjau urut seluruh pad terisi, maupun pola Demo MIDI bawaan / berkas `.mid` eksternal.
3. **Bahasa dan ejaan profesional secara konsisten:** Seluruh label UI, dialog, notifikasi singkat (toast), pesan galat, dokumentasi, dan fitur *Rapikan Bahasa* di Sesi Excel mengikuti ejaan Indonesia baku (EYD/PUEBI) dan terminologi audio/karawitan yang rapi.
4. **Kesiapan kerja tim rekaman & pengarsipan (pembaruan seketika tanpa tutup-buka):** Mendukung penuh format `.wav`, `.aif`, `.aiff`, dan `.flac`; setiap rekaman yang baru dimasukkan, pad yang bertambah, variasi yang diganti/dihapus, maupun hasil `Rekam .WAV` **langsung termuat dan bisa dimainkan seketika** tanpa perlu menutup dan membuka ulang aplikasi; pratinjau audio langsung dari baris terpilih di Sesi Excel; penambahan pad cepat (`+ Pad`); ganti/hapus variasi individual (`V1`, `V2`, ...); lampu pad menyala saat MIDI/Demo berbunyi; dan tata letak pad tetap rapi saat pad bertambah banyak.
5. **Lintas platform Windows & macOS:** Seluruh perubahan menggunakan API JUCE 8 standar tanpa ketergantungan OS spesifik, terdaftar di `CMakeLists.txt`, dan siap dikompilasi untuk Windows x64 maupun macOS Universal.

### Non-Sasaran (Non-Goals)
- **Mode dua tampilan (Publik vs. Studio):** Ditunda hingga tahap publikasi; saat ini fokus pada satu antarmuka studio yang jelas dan dipandu dengan baik untuk pemakaian internal.
- **Tanda tangan digital (code signing) / notarization installer:** Di luar cakupan perubahan kode ini.
- **Pengolahan DSP baru di luar fitur yang ada** (misalnya kompresor atau delay baru): Tidak dibutuhkan untuk target kesiapan operasional ini.

### Anti-Sasaran (Anti-Goals)
- Tur tutorial tidak boleh mengunci atau menghambat pengguna internal yang sudah terbiasa (wajib bisa dilewati satu klik atau tombol `Esc`, dan tidak muncul otomatis terus-menerus setelah ditutup).
- Pemutaran audio Demo atau pratinjau Sesi Excel tidak boleh menyebabkan glitch atau alokasi memori di audio thread (`processBlock`).
- Perubahan tidak boleh merusak kompatibilitas file sesi Excel/CSV lama (termasuk file lama yang masih menulis header `INTRUMEN` atau folder `Samples/.../kethuk`).

## 3. Batasan Teknis & Kualitas
- Stack: CMake >= 3.22, C++17, JUCE 8.0.6 (`VST3`, `Standalone`, `AU` di macOS, `LV2` di Linux).
- Desain visual mengikuti `DESIGN.md` dan `Source/SadalarasPalette.h` (dial `ENERGY 2 / RHYTHM 2 / MOTION 1`).
- Tidak membuat aset gambar/foto baru tanpa permintaan eksplisit; hanya memperbaiki ilustrasi vektor fallback bawaan untuk tab `Lainnya`.
- Aturan `antislop` dijalankan dalam **Mode 2 (Setelah selesai)**: setelah seluruh implementasi dan verifikasi build selesai, dibuat laporan audit bernomor (`anti-slop/audit-002-2026-12-13.md`) agar pengguna memilih item yang ingin dipoles.
- Tidak menggunakan tanda em dash (`—`) pada seluruh teks UI dan dokumentasi.

## 4. Pendekatan yang Dipertimbangkan & Keputusan

| Pendekatan | Ringkasan | Pertimbangan & Trade-off |
|---|---|---|
| **A: Pembaruan Terpadu** | Membangun seluruh fitur panduan interaktif, pemutar Demo audio+MIDI, ejaan profesional, preview audio di Sesi Excel, serta perbaikan pad/format sekaligus di antarmuka saat ini. | Utuh dan langsung bermanfaat bagi tim rekaman, arsip, maupun pengguna baru; cakupan menengah-besar. |
| **B: Perbaikan Kritis Dulu** | Hanya memperbaiki bug kritis (Tooltip aktif, Demo audio, ejaan, dukungan `.aif/.flac`, lampu pad), menunda tur interaktif & fitur produktivitas arsip. | Lebih cepat selesai, namun pengguna baru belum punya tur layar dan tim arsip belum bisa pratinjau audio di Sesi Excel. |
| **C: Mode Publik vs. Studio** | Menambah sakelar dua mode antarmuka terpisah. | Memecah layout `DESIGN.md` dan menambah beban perawatan saat aplikasi masih untuk internal. |

**Keputusan pengguna:** **Kombinasi Pendekatan A dan B**, sedangkan **Pendekatan C ditunda**. Artinya seluruh perbaikan kritis dan fondasi keandalan (B) dikerjakan sebagai prioritas utama, digabung dengan fitur panduan interaktif, pemutar Demo fleksibel, dan produktivitas tim pengarsipan (A) agar aplikasi langsung siap pakai secara profesional di Windows dan macOS.

## 5. Rancangan Subsistem

### 5.1 Sistem Tutorial Interaktif & Tooltip Menyeluruh
1. **Tooltip Aktif (`juce::TooltipWindow`)**
   - Menambahkan anggota `juce::TooltipWindow tooltipWindow { this, 450 };` pada `VLTSadalarasAudioProcessorEditor` dan `SessionEditorContent`.
   - Menambahkan tooltip informatif (fungsi + petunjuk singkat cara pakai) pada **100% elemen interaktif**:
     - Header: pemilih preset, tombol `Simpan`, `Slendro`, `Pelog`, `DEMO`, pemilih daftar Demo (`v`), `Sesi Excel`, `Muat Ulang`, `Rekaman...`, `Panduan`.
     - Baris 9 instrumen (`Kendang` s.d. `Lainnya`) beserta karakter singkat tiap instrumen.
     - Panggung visual (`InstrumentDisplay`), pemilih alat tambahan (`alatBox`), meter level stereo (`StereoLevelMeter`), kurva ADSR (`AdsrCurveDisplay`), roda pitch bend (`PitchWheelComponent`).
     - Tab `Suara & Pitch` dan `Efek & Ruang`, lencana suara aktif (`voiceBadgeLabel`), `variationBox`, `velCurveBox`, `Pitet`, `Vel. Layer`, `Muat .MID`, `Rekam .WAV`, dan **seluruh 15 kenop rotary** (dengan keterangan klik ganda untuk reset ke nilai baku).
     - Panel variasi (`VariationPanel`): tombol variasi, geser kiri/kanan, mode urut, reset urutan, dan `+ Pad`.
     - Papan pad (`LarasKeyboardComponent`): petunjuk klik, keyboard komputer, klik kanan, Shift+seret, dan seret berkas audio.
     - Jendela Sesi Excel (`SessionEditorWindow`): seluruh 9 tombol aksi di bilah atas, filter instrumen, kotak pencarian, seluruh 9 kolom editor bawah, tombol `Pilih Audio...`, dan tombol `Putar / Henti`.
2. **Tombol `Panduan` di Header & Komponen `TutorialOverlay` (`Source/TutorialOverlay.h` / `.cpp`)**
   - Menambahkan tombol `Panduan` di header kanan. Klik membuka menu cepat atau langsung memulai **Tur Interaktif** serta pilihan **Ringkasan Pintasan Papan Ketik**.
   - `TutorialOverlay` adalah overlay transparan gelap di atas `VLTSadalarasAudioProcessorEditor` yang melubangi/menyorot area target nyata (`juce::Rectangle<int>`) dengan bingkai aksen perunggu dan kartu penjelasan yang posisinya menyesuaikan ruang (tidak pernah keluar dari batas jendela).
   - **Tur Lengkap 14 Langkah:**
     1. *Selamat Datang & Pilih Instrumen* (menyorot bilah instrumen + `Lainnya`).
     2. *Pilih Laras & Preset* (menyorot `SLENDRO`, `PELOG`, dan daftar Preset).
     3. *Panggung Visual & Status Rekaman* (menyorot `InstrumentDisplay` termasuk status jumlah rekaman & gelombang).
     4. *Papan Pad & Cara Memainkan* (menyorot `LarasKeyboard` + cara klik, ketik QWERTY, seret audio, dan tambah pad).
     5. *Ruang Variasi & Pengaturan Urutan Pad* (menyorot `VariationPanel` termasuk `+ Pad` dan klik kanan variasi).
     6. *Pemutar Demo (Rekaman & MIDI)* (menyorot tombol `DEMO` dan tombol pemilih sumber Demo).
     7. *Rak Suara, Efek & Rekam .WAV* (menyorot rak kontrol kanan dan kedua tab).
     8. *Sesi Excel & Manajemen Rekaman* (menyorot `Sesi Excel` dan `Rekaman...` untuk tim pencatat/pengarsipan).
   - Kontrol di kartu tur: indikator langkah (`Langkah 1 dari 8`), tombol `Sebelumnya`, `Lanjut` / `Selesai`, `Lewati`, tombol `Esc` untuk menutup, serta pilihan status *"Jangan tampilkan otomatis saat dibuka"* (disimpan ke berkas kecil `settings.xml` di folder data aplikasi user lintas OS via `VLTSadalarasAudioProcessor::getUserSettingsFile()`, default otomatis tampil hanya pada kunjungan pertama).

### 5.2 Pemutar Demo Terpadu (Rekaman Audio Terpilih + Pratinjau Pad + MIDI)
1. **Komponen `AudioDemoPlayer` (`Source/AudioDemoPlayer.h`)**
   - Menggunakan **streaming langsung dari disk** berbasis `juce::AudioFormatReaderSource` + `juce::BufferingAudioSource` (pada `juce::TimeSliceThread` latar belakang) + `juce::ResamplingAudioSource` agar mendukung rekaman `.wav`, `.aif`, `.aiff`, dan `.flac` berdurasi panjang (termasuk rekaman ensambel > 10 menit) tanpa lonjakan RAM dan tanpa membekukan UI/DAW saat memuat berkas *(keputusan teknis pelaksana)*.
   - Di `processBlock`, pembacaan bersifat non-blocking (`ScopedTryLockType`) dan di-mix pada jalur **post-FX (dry)**: melewati EQ/Warna/Warmth/Reverb/Pan instrumen aktif dan **tidak ikut terekam** ke `Rekam .WAV`, tetapi tetap melewati **Master Gain**, **Stereo Meter**, dan **Osiloskop** agar tim arsip mendengar rekaman asli secara objektif tanpa terwarnai efek instrumen yang sedang dipilih *(keputusan teknis pelaksana)*.
   - Mendukung:
     - `start()` / `stop()` / `isPlaying()`
     - `setLooping(bool)` (default `false` untuk rekaman penuh/pratinjau baris, dengan opsi ulang di menu Demo)
     - `getProgressNormalized()`, `getPositionSeconds()`, `getDurationSeconds()`, `getClipName()`
   - Menyediakan jalur pratinjau terpisah (**Audition / Preview**) untuk tombol `Putar / Henti` di Sesi Excel agar pratinjau baris tidak menimpa pilihan rekaman Demo utama pengguna.
   - **Koeksistensi pemutaran:** Demo audio, Demo MIDI, dan pratinjau Sesi Excel bersifat saling eksklusif (memulai salah satu otomatis menghentikan yang lain). Mengganti instrumen/laras otomatis menghentikan/memperbarui pola MIDI adaptif atau Pratinjau Pad, sedangkan berkas audio Demo yang dipilih secara eksplisit tetap dapat didengarkan hingga pengguna menekan `STOP` *(keputusan teknis pelaksana)*.
2. **Peningkatan `MidiDemoPlayer` (`Source/MidiDemoPlayer.h`)**
   - Menambahkan dukungan **Tempo (BPM)** yang dapat diatur (baku 110 BPM, pilihan 70 / 90 / 110 / 130 / 150 BPM) dengan skala waktu event MIDI proporsional.
   - Menambahkan mode **Pratinjau Semua Pad Terisi (`buildPadPreviewForBank`)**: memainkan secara berurutan setiap pad yang memiliki rekaman pada instrumen aktif sehingga tim rekaman/arsip dapat mengaudit seluruh pad sekali klik.
   - Memperbaiki penamaan demo ketika instrumen adalah `Lainnya` (memakai nama alat tambahan yang aktif).
   - Memungkinkan kembali dari `.mid` eksternal ke pola adaptif atau rekaman audio kapan saja.
3. **Daftar Pilihan Demo & Alur Pemilihan (`PluginProcessor` + `PluginEditor`)**
   - Struktur `DemoSourceItem` di `PluginProcessor`:
     - `enum class DemoKind { AudioFile, PadPreview, AdaptiveMidi, ExternalMidi }`
     - Daftar dinamis yang dikumpulkan dari:
       1. **Rekaman Demo (Sesi Excel):** seluruh baris sesi yang kolom `INSTRUMEN`-nya bernilai `DEMO` dan berkas audionya valid (termasuk menampilkan tanda jika berkas belum ditemukan).
       2. **Rekaman Tersimpan (`Recordings/`):** berkas `.wav/.aif/.aiff/.flac` di folder `Recordings` milik pustaka maupun folder pengguna (`Documents/VLT Sadalaras/Recordings`), termasuk hasil `Rekam .WAV` terbaru.
       3. **Rekaman dari Pad Instrumen Aktif:** sub-menu berisi semua variasi audio yang saat ini dimuat di pad instrumen aktif, sehingga rekaman apa pun yang baru diseret/diinput ke pad bisa langsung dipilih untuk diputar di Demo.
       4. **Pratinjau Semua Pad Terisi:** memutar urut seluruh pad instrumen aktif yang memiliki audio.
       5. **Pola Demo MIDI Bawaan** (+ sub-menu pilih Tempo BPM) & **Muat Berkas MIDI (`.mid`)...**
       6. **Pilih Berkas Audio Demo...** (memilih berkas audio langsung dari Explorer/Finder; otomatis terpilih dan siap diputar di Demo).
   - **Perilaku tombol `DEMO` + tombol pemilih (`v`) di header:**
     - Klik tombol pemilih (`v`) membuka popup menu daftar di atas dengan tanda centang pada sumber Demo yang sedang dipilih; memilih salah satu langsung menetapkannya sebagai sumber Demo aktif dan mulai memutarnya.
     - Klik tombol `DEMO` langsung memutar / menghentikan sumber Demo yang terakhir dipilih. Jika pengguna belum pernah memilih secara manual dan ada rekaman valid pada baris `DEMO` di Sesi Excel, sumber awal otomatis mengarah ke rekaman Demo sesi pertama; jika tidak ada, otomatis memakai pola demo adaptif instrumen aktif.
     - Indikator di `InstrumentDisplay` menampilkan teks `"Demo: <Nama> (00:12 / 00:34)"` beserta bilah progres tipis saat Demo audio sedang berjalan.

### 5.3 Standarisasi Ejaan & Bahasa Profesional
1. **Audit & Penyeragaman Teks UI + Dokumentasi**
   - Seluruh label tombol utama konsisten berbahasa Indonesia profesional (tetap ringkas agar muat pada lebar minimum 880 px):
     - `Simpan`, `SLENDRO`, `PELOG`, `DEMO`, `v` (Pilih Demo), `Sesi Excel`, `Muat Ulang`, `Rekaman...`, `Panduan`.
     - Tab rak: `SUARA & PITCH`, `EFEK & RUANG`; tombol: `Muat .MID`, `Rekam .WAV` / `Henti Rekam`, `Pitet`, `Vel. Layer`.
     - Dropdown variasi: `Bergilir (Round-Robin)`, `Acak`, `Pilih Manual`.
     - Dropdown dinamika: `Dinamika: Lembut`, `Dinamika: Normal`, `Dinamika: Kuat`.
     - Jendela Sesi Excel: `Impor Excel`, `Simpan`, `Simpan Sebagai...`, `Rapikan Bahasa`, `+ Baris`, `+ Rekaman`, `Duplikat`, `Hapus`, `Urungkan`, `Pilih Audio...`, `Putar` / `Henti`.
   - Sapaan konsisten memakai bentuk formal (`Anda`), memperbaiki typo `INTRUMEN` pada pesan galat, menyelaraskan `Kenong / Kethuk` di dokumentasi (`PANDUAN.md`, `README.md`) dan tooltip, serta mengganti teks pengembang `"PLACEHOLDER ILUSTRASI..."` di `InstrumentDisplay`.
   - Pintasan papan ketik menampilkan `Cmd` pada macOS (`#if JUCE_MAC`) dan `Ctrl` pada Windows/Linux.
2. **Perluasan `SessionTemplateIO::normalizeProfessionalLanguage()`**
   - Menstandarkan spasi ganda, spasi sebelum/sesudah tanda baca (`,`, `.`, `;`, `:`, `(` dan `)`), kapitalisasi awal deskripsi, istilah mikrofon/audio (`Dynamic`, `Condenser`, `Ribbon`, `Shure`, `SM58`, `SM57`, `ms`, `Hz`, `kHz`, `dB`), dan istilah gamelan (`Pitet`, `Obyog`, `Ponoragan`).
   - **Perlindungan data arsip *(keputusan teknis pelaksana)*:** Menjaga perbedaan sub-instrumen arsip (`KEMPUL` tetap `KEMPUL`, `KETHUK` tetap `KETHUK`) dan catatan tuning khusus (`t = B`, `Slendro / Pelog`) tanpa menimpanya secara paksa; hanya menormalisasi variasi ejaan/kapitalisasi yang jelas (`Kendhang` -> `KENDANG`, `Selompret` -> `SLOMPRET`, `slendro` -> `Slendro`, `pelog` -> `Pelog`, `non laras` -> `Non-Laras`).
   - Memperluas tombol `Urungkan` di `SessionEditorWindow` agar mendukung pembatalan perubahan `Rapikan Bahasa` (snapshot sesi penuh sebelum dirapikan), lalu memanggil `notifyChanged(true)` agar hasil langsung tersimpan otomatis dan tersinkronisasi ke bank pad.

### 5.4 Pembenahan Inti, Papan Pad & Produktivitas Pengarsipan
1. **Dukungan Multi-Format Audio Penuh (`.wav`, `.aif`, `.aiff`, `.flac`)**
   - Memperbarui pencarian berkas di `SampleBank.cpp` (`hasAnyWavRecursive`, folder nada, berkas datar, dan `resolveWavPath` `nameIndex`) dari hanya `"*.wav"` menjadi `"*.wav;*.aif;*.aiff;*.flac"`.
   - Pada `resolveWavPath`, tidak memaksa menambahkan `.wav` apabila nama berkas sudah berekstensi `.aif/.aiff/.flac`, serta mencocokkan stem dengan semua ekstensi didukung.
   - Memperbarui dialog `FileChooser` di `SessionEditorWindow.cpp` (`addRecordings` dan `assignWavToSelectedRow`) untuk menerima `"*.wav;*.aif;*.aiff;*.flac"`.
2. **Pratinjau Audio Langsung di Sesi Excel (`SessionEditorWindow`)**
   - Menambahkan tombol `Putar` / `Henti` di samping `Pilih Audio...` pada panel editor bawah.
   - `SessionEditorWindow` menerima callback `onPreviewAudio(const juce::File&)` dan `isPreviewPlaying()` dari `PluginEditor` yang meneruskannya ke `PluginProcessor::toggleSessionPreviewAudio(file)`.
   - Bila berkas pada baris terpilih tidak ditemukan atau kosong, tampil pesan status yang jelas. Saat jendela Sesi Excel ditutup, pratinjau otomatis berhenti.
3. **Peningkatan Papan Pad & Panel Variasi**
   - **Lampu pad menyala hidup:** `LarasKeyboardComponent::paint()` memeriksa `keyboardState.isNoteOn(1, slot.midiNote)` (selain `i == pressedSlotIndex`), dan `timerCallback()` di `PluginEditor` memicu `larasKeyboard.repaint()` saat ada perubahan status tombol aktif sehingga pad menyala saat Demo MIDI, Pratinjau Pad, atau MIDI eksternal berbunyi.
   - **Tombol `+ Pad` langsung terlihat:** Menambahkan tombol `+ Pad` di bar atas `VariationPanel` (selalu terlihat, memanggil pemilihan berkas audio untuk membuat pad baru, dengan tooltip jelas).
   - **Pengelolaan variasi individual (`V1`, `V2`, ...):** Klik kanan pada tombol variasi di `VariationPanel` menampilkan menu: *Putar Variasi Ini*, *Hapus Variasi Ini dari Sesi* (dengan dukungan `Urungkan` / Undo), dan *Buka Lokasi Berkas*. Bila variasi yang dihapus merupakan satu-satunya variasi tersisa pada pad tersebut, hanya `row.wavPath` yang dikosongkan agar pad beserta metadata arsipnya (`keterangan`, `mic`, `player`) tetap utuh; bila pad memiliki 2+ baris variasi, baris variasi tersebut dihapus *(keputusan teknis pelaksana)*.
   - **Skalabilitas jumlah pad:** `LarasKeyboardComponent` mendukung hingga 3 baris otomatis saat pad perkusi/tambahan melebihi 16 buah (hingga 24 pad tetap nyaman di dalam area tanpa terpotong), dan apabila lebih dari 24 pad, papan pad dapat digulir secara vertikal melalui `juce::Viewport` agar setiap pad tetap besar dan terbaca.
   - **Ilustrasi bawaan tab `Lainnya`:** Menambahkan `case InstrumentId::Lainnya:` pada `InstrumentDisplay::drawFallbackIllustration()` berupa siluet instrumen tradisi / gelombang akustik berbingkai perunggu agar tidak kosong saat foto alat tambahan belum diunggah.
4. **Preset Menyimpan Konteks Alat Tambahan & Urutan Pad**
   - `PresetManager::savePreset` dan `loadPreset` menyimpan `padOrder` khusus untuk **instrumen aktif pada preset tersebut** (bukan menimpa semua 9 instrumen sekaligus) serta `lainnyaAlat` bila instrumen aktif adalah `Lainnya`. Saat memuat preset lama atau preset bawaan yang tidak memiliki atribut tersebut, urutan pad dan pilihan `lainnyaAlat` pengguna saat ini **tetap dipertahankan** *(keputusan teknis pelaksana)*.

### 5.5 Ketentuan yang Diserahkan kepada Pelaksana (Builder)
- Ukuran piksel pasti tombol header baru (`Panduan` dan pemilih `v` di samping `DEMO`) selama tetap rapi di batas lebar minimum 880 px (atau penyesuaian batas minimum wajar mis. 920 px bila diperlukan agar tidak ada teks terpotong).
- Detail tata letak internal `TutorialOverlay` (penentuan apakah kartu keterangan muncul di atas atau di bawah area sorotan secara otomatis berdasarkan ruang tersisa).
- Struktur unit test / verifikasi headless kecil bila ingin menguji logika `SessionTemplateIO::normalizeProfessionalLanguage`, `AudioDemoPlayer`, dan `SampleBankLoader` secara otomatis di samping build & verifikasi langsung aplikasi Standalone + VST3.

## 6. Rencana Verifikasi & Audit Akhir
1. Kompilasi bersih (`cmake --build build --config Release --parallel`) menghasilkan `VLT Sadalaras.exe` (Standalone) dan `VLT Sadalaras.vst3` tanpa error/warning baru, serta memverifikasi kompatibilitas kode C++17 / JUCE 8 untuk macOS (`CMakeLists.txt` & tidak ada kode khusus Windows).
2. Menjalankan aplikasi Standalone secara langsung untuk memeriksa:
   - Munculnya tooltip di seluruh kontrol jendela utama dan Sesi Excel.
   - Berjalannya tombol `Panduan` dan seluruh tur `TutorialOverlay` 14 langkah (termasuk `Esc` dan penyimpanan status otomatis).
   - Pemutaran rekaman audio melalui pemilih `DEMO`, pratinjau semua pad, pola MIDI + tempo, serta tombol `Putar / Henti` di Sesi Excel.
   - Penambahan pad otomatis (`+ Pad`, drag-and-drop, Sesi Excel), hapus variasi individual, lampu pad hidup saat Demo, dan `Rapikan Bahasa`.
3. Setelah semuanya berjalan baik: menjalankan **Audit Antislop Mode 2** dan menulis hasil bernomor ke `anti-slop/audit-002-2026-12-13.md` untuk ditinjau pengguna.
