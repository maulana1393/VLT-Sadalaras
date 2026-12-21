# Piano Utama dan Pusat Bantuan Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Jadikan piano 88 tampilan awal global, sediakan penempatan audio pada nada kosong dengan mapping aman, dan pusat bantuan pilihan-topik yang mudah diikuti.

**Architecture:** Pertahankan JUCE dan `PianoKeyboardGeometry`; simpan mapping MIDI custom melalui sesi yang sudah ada dan jalur undo. Pisahkan UI help dari logika bank; pilihan tampilan tetap app setting global.

**Tech Stack:** C++17, JUCE 8.0.6, CMake, `VLTSadalarasTests`.

**Spec:** `docs/superpowers/specs/2026-12-21-piano-help-design.md`

## Global Constraints
- Tanpa konversi 12-TET atau transposisi audio otomatis.
- A0–C8 (MIDI 21–108), mapping drop harus tepat pada tuts hitam/putih.
- Pad tetap tersedia; preferensi tampilan berlaku global lintas instrumen.
- UI/copy berbahasa Indonesia dan mempertahankan identitas desain `DESIGN.md`.
- Jangan menimpa/menghapus `dist-1.5.0/` (sudah untracked sebelum kerja).

## Review Focus
- Nada piano kosong versus terisi: test hit-test dan penciptaan slot versus variasi.
- Benturan MIDI note custom dengan slot instrumen bawaan: test pemetaan/reload.
- Undo/reopen sesi setelah custom note: test round-trip dan undo.
- Batas oktaf A0/C8: test tombol tidak wrap atau melampaui range.
- Bantuan dibuka/dismiss berulang: test tidak memblokir input, fokus atau memunculkan toast beruntun.

---

### Task 1: Simpan dan pilih tampilan global Piano/Pad

**Files:** `Source/PluginEditor.cpp`, `Source/PluginEditor.h`, `Tests/SadalarasTests.cpp`, `README.md`, `PANDUAN.md`

**Interfaces:** Pertahankan app setting `keyboardLayout`; nilai awal `piano88`. Gunakan nilai `pad` untuk Pad dan `piano88` untuk Piano. TUTS boleh tetap tersedia sebagai mode lanjutan, bukan bagian siklus utama.

- [ ] Tambahkan test helper/aturan default layout: setting kosong menghasilkan Piano88; nilai `pad` menghasilkan Pad; pergantian instrumen tidak mengubah nilai.
- [ ] Jalankan test terkait untuk memastikan gagal pada default lama.
- [ ] Ubah pembacaan setting dan tombol pilihan menjadi dua mode utama yang eksplisit, serta simpan nilai secara global.
- [ ] Perbarui tooltip/panduan mulai cepat agar alur menunjukkan piano terlebih dahulu.
- [ ] Jalankan test layout dan build Windows Release.

### Task 2: Drop audio ke nada piano kosong

**Files:** `Source/LarasKeyboard.cpp`, `Source/LarasKeyboard.h`, `Source/PluginProcessor.cpp`, `Source/PluginProcessor.h`, session/model loader files, `Tests/SadalarasTests.cpp`

**Interfaces:** Drop berisi target MIDI note, bukan hanya slot index. Tuts terisi menambah variasi; tuts kosong membuat custom mapping tersimpan pada note itu. Gunakan API processor baru bertarget note, jangan memaksa `addRecordingsToSlot(-1, ...)`.

- [ ] Tambahkan test red untuk membuat mapping kosong di MIDI putih/hitam dan menolak di luar 21–108.
- [ ] Tambahkan test bahwa tuts terisi tetap menambah variasi, bukan slot duplikat.
- [ ] Implementasikan target-note callback dari `LarasKeyboardComponent` ke processor.
- [ ] Persist custom mapping dengan format kompatibel sesi lama dan pastikan `midiToSlotIndex` unik setelah reload.
- [ ] Tambahkan undo/redo regression untuk custom mapping.
- [ ] Jalankan suite headless dan pemeriksaan round-trip file/session.

### Task 3: Geser oktaf terbatas dan keadaan batas

**Files:** `Source/PianoKeyboardGeometry.h`, `Source/LarasKeyboard.cpp/.h`, `Source/PluginEditor.cpp/.h`, `Tests/SadalarasTests.cpp`

**Interfaces:** View range adalah rentang piano bergeser per oktaf dengan clamp dalam MIDI 21–108; mapping MIDI tidak berubah. Sediakan `shiftPianoRange(int octaveDelta)` dan getter range untuk UI/test.

- [ ] Test batas bawah/atas, langkah oktaf, dan note-to-rect/hit-test di rentang yang tampil.
- [ ] Implementasikan range window dan clamp; jangan wrap.
- [ ] Tambahkan kontrol turun/naik oktaf, label rentang, disabled state pada batas.
- [ ] Pastikan tuts hitam/putih kosong tetap drop target dan label audio terisi benar.
- [ ] Jalankan test geometri + interaksi headless yang tersedia.

### Task 4: Pusat bantuan Q&A pilihan-topik

**Files:** `Source/TutorialOverlay.h/.cpp`, `Source/PluginEditor.cpp/.h`, `Tests/SadalarasTests.cpp`

**Interfaces:** Pisahkan start ringkas dari pusat bantuan. Topik minimum: memasukkan audio, oktaf, mendengar, Pad/Piano, mengganti/menghapus audio. Setiap jawaban memiliki `targetBounds`, satu instruksi dan tombol tutup/aksi.

- [ ] Tambahkan test model/daftar topik dan target untuk topik yang bisa diuji tanpa UI.
- [ ] Implementasikan kartu pembuka berisi Mulai, Tanya, Lewati; Q&A tidak menggunakan chat bebas.
- [ ] Tampilkan jawaban satu per satu dan sorot kontrol yang relevan tanpa mengunci input/tur wajib.
- [ ] Pangkas pesan toast/pop-up yang bertumpuk; pertahankan menu Panduan untuk membuka bantuan lagi.
- [ ] Revisi tur lama agar orientasi awal piano dan jumlah langkah pendek/bertahap.
- [ ] Uji tombol Esc, buka-tutup berulang, navigasi keyboard, dan fokus.

### Task 5: Sinkronisasi dokumentasi dan verifikasi akhir

**Files:** `README.md`, `PANDUAN.md`, `DESIGN.md`, tests/build outputs

- [ ] Perbarui seluruh langkah mulai, tampilan utama, penempatan audio, batas rentang, dan Q&A agar konsisten.
- [ ] Jalankan `cmake --build build --config Release --parallel` dan `build/VLTSadalarasTests_artefacts/Release/VLTSadalarasTests.exe`.
- [ ] Jalankan `git diff --check`; periksa status dan pastikan `dist-1.5.0/` tak tersentuh.
- [ ] Rekam keterbatasan verifikasi: build lokal Windows berbeda dari CI macOS/Linux.
