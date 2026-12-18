# VLT Sadalaras Operational Readiness Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make VLT Sadalaras fully operational, professionally worded, interactively guided, and capable of instantly loading and playing user-selected audio recordings in Demo and Sesi Excel across Windows and macOS without restarting.

**Architecture:** Build on the existing JUCE 8.0.6 / C++17 codebase by adding two focused cross-platform modules (`AudioDemoPlayer` for disk-streaming audio demo/audition playback and `TutorialOverlay` for the 8-step interactive spotlight guide), expanding `MidiDemoPlayer`, `SampleBankLoader`, `SessionTemplateIO`, `PresetManager`, `VariationPanel`, `LarasKeyboardComponent`, `InstrumentDisplay`, `SessionEditorWindow`, and `PluginProcessor`/`PluginEditor`, and adding a headless C++ test executable (`VLTSadalarasTests`) to verify core logic with TDD alongside full Release builds.

**Tech Stack:** C++17, CMake >= 3.22, JUCE 8.0.6 (`juce_audio_utils`, `juce_audio_formats`, `juce_audio_processors`, `juce_audio_basics`, `juce_gui_basics`, `juce_core`), MSVC (Windows x64) / Clang (macOS Universal via CI).

**Spec:** [2026-12-13-sadalaras-readiness-design.md](file:///D:/VLT%20Sadalaras/docs/superpowers/specs/2026-12-13-sadalaras-readiness-design.md)

## Global Constraints
- C++17 and CMake >= 3.22; pure cross-platform JUCE 8 APIs only (no OS-specific headers); register every new source file in `CMakeLists.txt`.
- Keyboard shortcuts use `juce::ModifierKeys::commandModifier`; displayed shortcut labels use `Cmd` under `#if JUCE_MAC` and `Ctrl` otherwise.
- Zero em dash (`—`) characters in any UI text, tooltips, dialogs, or documentation.
- Visual palette strictly follows `DESIGN.md` and `Source/SadalarasPalette.h` (`ENERGY 2 / RHYTHM 2 / MOTION 1`).
- Do not fabricate external image assets; only draw fallback vector illustration for `InstrumentId::Lainnya`.
- Backward compatibility: `SessionTemplateIO` must keep parsing legacy `INTRUMEN` headers, `SampleBankLoader` must keep legacy `kethuk` folder fallback, and `PresetManager` must preserve user `padOrder` and `lainnyaAlat` when loading presets without those attributes.
- Instant live reload: newly added pads, recordings, replaced/removed variations, Sesi Excel edits, and `Rekam .WAV` outputs must become immediately playable and visible without closing and reopening the application.
- Audio thread (`processBlock`) must remain lock-free/try-lock only with zero heap allocations; Demo audio and Sesi Excel preview mix post-FX (dry), bypass `Rekam .WAV`, and still flow through Master Gain, Stereo Meter, and Oscilloscope.
- Antislop runs in **Mode 2 (After)**: complete implementation and verification first, then write numbered audit findings to `anti-slop/audit-002-2026-12-13.md` for user approval.

## Review Focus
- **Non-WAV audio extensions (`.aif`, `.aiff`, `.flac`) in `resolveWavPath` and `Samples/` folders:** a file named `gong.flac` or `kendang.aif` referenced by filename only or placed in `Samples/` must resolve and load cleanly without having `.wav` blindly appended.
- **Destructive corruption in `Rapikan Bahasa`:** archival sub-instruments (`KEMPUL`, `KETHUK`) and tuning notes (`t = B`, `Slendro / Pelog`) must remain intact while typos/spacing are fixed, and `Urungkan` in `SessionEditorWindow` must fully revert `Rapikan Bahasa`.
- **Removing the last variation (`V1`) of a pad:** choosing *Hapus Variasi Ini dari Sesi* on a pad's sole session-backed variation must clear `wavPath` while keeping the pad and its archival metadata (`keterangan`, `mic`, `player`), rather than deleting the row and losing archival notes.
- **Unplayable or missing audio files in Demo / Sesi Excel preview:** selecting a missing or corrupt file for Demo or Sesi Excel `Putar` must fail safely with a clear Indonesian status/toast message, never crash, and never leave buttons stuck in `STOP`/`Henti` state.
- **Live refresh after recording or editing without restart:** finishing `Rekam .WAV`, assigning a file in Sesi Excel, or adding/replacing a variation must update the active bank, waveforms, and Demo source list immediately on the next click without reopening the app.

---

### Task 1: Headless Unit Test Target & Multi-Format `SampleBankLoader` + Variation Source Tracking

**Files:**
- Modify: `D:\VLT Sadalaras\CMakeLists.txt`
- Modify: `D:\VLT Sadalaras\Source\SampleBank.h`
- Modify: `D:\VLT Sadalaras\Source\SampleBank.cpp`
- Create: `D:\VLT Sadalaras\Tests\SadalarasTests.cpp`

**Interfaces:**
- Consumes: `InstrumentModel.h`, `SessionTemplate.h`
- Produces:
  - `SampleVariation::sourceFile` (`juce::File`) and `SampleVariation::sessionRowIndex` (`int`, `-1` if loaded from `Samples/` disk folder)
  - `SampleBankLoader::isSupportedAudioFile(const juce::File&)` (`static bool`)
  - `SampleBankLoader::getAudioWildcard()` (`static juce::String` returning `"*.wav;*.aif;*.aiff;*.flac"`)
  - Updated `SampleBankLoader::loadBank(...)` and `SampleBankLoader::resolveWavPath(...)` supporting `.wav`, `.aif`, `.aiff`, `.flac`
  - CMake console test target `VLTSadalarasTests`

- [ ] **Step 1: Add `VLTSadalarasTests` executable to `CMakeLists.txt` and write initial failing tests in `Tests/SadalarasTests.cpp`**
  - Add `juce_add_console_app(VLTSadalarasTests PRODUCT_NAME "VLTSadalarasTests")` in `CMakeLists.txt` (guarded by `option(VLT_BUILD_TESTS "Build headless tests" ON)`) linking `juce::juce_audio_formats`, `juce::juce_audio_basics`, `juce::juce_core`, compiling `Tests/SadalarasTests.cpp`, `Source/SampleBank.cpp`, `Source/SessionTemplate.cpp`.
  - In `Tests/SadalarasTests.cpp`, write failing tests:
    - `test_sample_bank_multiformat_and_source_tracking()`: creates temp `.wav` and `.aiff` files (using `juce::WavAudioFormat` and `juce::AiffAudioFormat`), tests `SampleBankLoader::isSupportedAudioFile`, tests `resolveWavPath("test_gong.aiff", ...)` resolves `.aiff` without appending `.wav`, tests `loadBank()` loads both `.wav` and `.aiff` from folders and from a `SamplingSession`, and asserts `variation->sourceFile` equals the file and `variation->sessionRowIndex` equals the matching row index (or `-1` for disk folder).

- [ ] **Step 2: Configure & build `VLTSadalarasTests` to verify failing compilation/test**
  - Run: `cmake --build "D:\VLT Sadalaras\build" --target VLTSadalarasTests --config Release --parallel`
  - Expected: FAIL because `sourceFile`, `sessionRowIndex`, `isSupportedAudioFile`, `getAudioWildcard` do not exist yet.

- [ ] **Step 3: Implement multi-format support & source tracking in `Source/SampleBank.h` and `Source/SampleBank.cpp`**
  - Add `juce::File sourceFile;` and `int sessionRowIndex = -1;` to `struct SampleVariation`.
  - Add `static bool isSupportedAudioFile(const juce::File& file);` and `static juce::String getAudioWildcard();` to `SampleBankLoader`.
  - In `loadWavFile(const juce::File& file, int sessionRowIdx = -1)`, populate `variation->sourceFile = file;` and `variation->sessionRowIndex = sessionRowIdx;`.
  - Replace all `"*.wav"` directory scans in `SampleBank.cpp` (`hasAnyWavRecursive`, per-note folder, flat files, percussion subdirs, percussion top files, `resolveWavPath` `nameIndex`) with `getAudioWildcard()`.
  - Fix `resolveWavPath` so files already ending with `.wav`, `.aif`, `.aiff`, or `.flac` are never given an extra `.wav` suffix, and extension-less names try `.wav`, `.aif`, `.aiff`, `.flac` in order.
  - Pass actual row index `static_cast<int>(rowIdx)` when loading session rows in `loadBank()`.

- [ ] **Step 4: Build & run `VLTSadalarasTests`**
  - Run: `cmake --build "D:\VLT Sadalaras\build" --target VLTSadalarasTests --config Release --parallel` then execute `D:\VLT Sadalaras\build\VLTSadalarasTests_artefacts\Release\VLTSadalarasTests.exe`.
  - Expected: exit code 0, all Task 1 assertions PASS.

---

### Task 2: Professional Indonesian Normalization & Archival Safety in `SessionTemplateIO`

**Files:**
- Modify: `D:\VLT Sadalaras\Source\SessionTemplate.cpp`
- Modify: `D:\VLT Sadalaras\Tests\SadalarasTests.cpp`

**Interfaces:**
- Consumes: `SessionTemplate.h`
- Produces:
  - Upgraded `SessionTemplateIO::normalizeProfessionalLanguage(SamplingSession& session)` preserving archival sub-instruments (`KEMPUL`, `KETHUK`) and tuning strings (`t = B`, `Slendro / Pelog`), fixing typos, audio terms, gamelan terms, punctuation spacing, and sentence capitalization.
  - Corrected error message text in `loadFromXlsx` (`INSTRUMEN` instead of `INTRUMEN`) while keeping parser compatibility for legacy `INTRUMEN` headers.
  - Professional Indonesian text in `buildQualityAdvice` and `createEmptyTemplate`.

- [ ] **Step 1: Add failing tests for `normalizeProfessionalLanguage` to `Tests/SadalarasTests.cpp`**
  - `test_normalize_professional_language_preserves_archive_and_fixes_typos()`:
    - Asserts `Kendhang` -> `KENDANG`, `Selompret` -> `SLOMPRET`, `slendro` -> `Slendro`, `non laras` -> `Non-Laras`.
    - Asserts `KEMPUL` stays `KEMPUL`, `KETHUK` stays `KETHUK`, `t = B` stays `t = B`, `Slendro / Pelog` stays `Slendro / Pelog`.
    - Asserts `"ditabuh  (pithet)tidak  lama , 50 milisecond"` -> `"Ditabuh (pitet) tidak lama, 50 ms"` (capitalized start, cleaned punctuation spacing, standardized `pitet`/`ms`).
    - Asserts `"1x shure SM 58 (dinamic) / kondenser"` -> `"1x Shure SM58 (Dynamic) / Condenser"`.
    - Asserts `loadFromXlsx` still accepts legacy `INTRUMEN` header and reports `INSTRUMEN` in error text.

- [ ] **Step 2: Build & run `VLTSadalarasTests` to verify the new test fails**
  - Expected: FAIL on normalization assertions.

- [ ] **Step 3: Implement upgraded `SessionTemplateIO::normalizeProfessionalLanguage` and clean Indonesian strings in `Source/SessionTemplate.cpp`**
  - Normalize extra spaces, space before `,`/`.`/`:`/`;`, missing space after `,` or `)` before letters, capitalize first letter of `keterangan` sentences.
  - Standardize audio terms: `Dinamic`/`dinamic` -> `Dynamic`, `condenser`/`kondenser`/`kondensor` -> `Condenser`, `ribbon` -> `Ribbon`, `shure` -> `Shure`, `SM 58` -> `SM58`, `SM 57` -> `SM57`, `milisecond`/`Milisecond`/`millisecond` -> `ms`, `khz` -> `kHz`, `hz` -> `Hz`, `db` -> `dB`.
  - Standardize gamelan spelling variants without erasing archival distinctions: `Kendhang`/`kendhang` -> `KENDANG` (in `instrumen` column), `Selompret`/`selompret` -> `SLOMPRET`, `slendro`/`SLENDRO` -> `Slendro`, `pelog`/`PELOG` -> `Pelog`, `non laras`/`non-laras`/`nonlaras` -> `Non-Laras`; leave `KEMPUL`, `KETHUK`, `t = B`, `Slendro / Pelog`, and custom instrument names intact (only trimming/collapsing spaces).
  - Standardize `pithet` -> `pitet` / `Pithet` -> `Pitet` and `obyog` -> `Obyog` / `ponoragan` -> `Ponoragan` in `motifRagam` and `keterangan`.
  - Fix `INTRUMEN` typo in `loadFromXlsx` error message (keep `col1Upper.contains("INTRUMEN") || col1Upper.contains("INSTRUMEN")` in parser) and polish `buildQualityAdvice`.

- [ ] **Step 4: Build & run `VLTSadalarasTests`**
  - Expected: exit code 0, all Task 1 + Task 2 tests PASS.

---

### Task 3: Disk-Streaming `AudioDemoPlayer` & Enhanced `MidiDemoPlayer` (BPM + Pad Preview)

**Files:**
- Create: `D:\VLT Sadalaras\Source\AudioDemoPlayer.h`
- Modify: `D:\VLT Sadalaras\Source\MidiDemoPlayer.h`
- Modify: `D:\VLT Sadalaras\CMakeLists.txt`
- Modify: `D:\VLT Sadalaras\Tests\SadalarasTests.cpp`

**Interfaces:**
- Consumes: `SampleBank.h`, `InstrumentModel.h`, JUCE `juce_audio_formats`, `juce_audio_basics`
- Produces:
  - `class AudioDemoPlayer`:
    - `explicit AudioDemoPlayer(juce::TimeSliceThread& backgroundThread);`
    - `~AudioDemoPlayer();`
    - `void prepareToPlay(double sampleRate, int samplesPerBlock);`
    - `void releaseResources();`
    - `bool loadAudioFile(const juce::File& file, juce::String& errorOut);`
    - `bool start();`
    - `void stop();`
    - `void setLooping(bool shouldLoop);`
    - `bool isLooping() const noexcept;`
    - `bool isPlaying() const noexcept;`
    - `bool hasLoadedFile() const;`
    - `juce::File getLoadedFile() const;`
    - `juce::String getClipName() const;`
    - `double getPositionSeconds() const noexcept;`
    - `double getDurationSeconds() const noexcept;`
    - `float getProgressNormalized() const noexcept;`
    - `void renderMixInto(juce::AudioBuffer<float>& destBuffer);` (real-time safe, `ScopedTryLockType`, mixes post-FX audio into `destBuffer` without overwriting existing samples)
  - Enhanced `MidiDemoPlayer`:
    - `void setTempoBpm(double bpm);` (clamped 60.0..180.0, default 110.0)
    - `double getTempoBpm() const noexcept;`
    - `void setLooping(bool shouldLoop);`
    - `bool isLooping() const noexcept;`
    - `void buildAdaptiveDemoForBank(const std::shared_ptr<LoadedInstrumentBank>& bank, const juce::String& customDisplayName = {});`
    - `void buildPadPreviewForBank(const std::shared_ptr<LoadedInstrumentBank>& bank, const juce::String& customDisplayName = {});`
    - `void clearCustomMidi();`

- [ ] **Step 1: Add failing tests for `AudioDemoPlayer` and enhanced `MidiDemoPlayer` in `Tests/SadalarasTests.cpp`**
  - `test_audio_demo_player_streams_and_handles_missing_file()`:
    - Verifies `loadAudioFile` on a nonexistent file returns `false`, populates Indonesian `errorOut`, and leaves `isPlaying() == false`.
    - Creates a temporary 48 kHz stereo `.wav` containing a 440 Hz sine wave (0.5 s), loads it into `AudioDemoPlayer`, prepares at 44100 Hz (testing resampling), calls `start()`, renders blocks via `renderMixInto`, asserts non-zero audio energy, progress advances between 0 and 1, and when finished with `looping == false` stops automatically (`isPlaying() == false`).
  - `test_midi_demo_player_tempo_and_pad_preview()`:
    - Builds a mock `LoadedInstrumentBank` with 3 slots (2 with variations, 1 empty).
    - Asserts `buildPadPreviewForBank` schedules NoteOn/NoteOff events ONLY for the 2 populated slots in order.
    - Asserts `setTempoBpm(160.0)` renders events faster than `setTempoBpm(80.0)`.

- [ ] **Step 2: Build & run `VLTSadalarasTests` to verify failure**
  - Expected: FAIL (`AudioDemoPlayer.h` not found / new `MidiDemoPlayer` methods missing).

- [ ] **Step 3: Implement `Source/AudioDemoPlayer.h`, enhance `Source/MidiDemoPlayer.h`, and register `Source/AudioDemoPlayer.h` in `CMakeLists.txt`**
  - Implement `AudioDemoPlayer` using `juce::AudioFormatManager` (basic formats), `juce::AudioFormatReaderSource`, `juce::BufferingAudioSource` (32768-sample read-ahead on the injected `TimeSliceThread`), and `juce::ResamplingAudioSource` (`readerSampleRate / hostSampleRate`).
  - Use a preallocated scratch `juce::AudioBuffer<float>` sized in `prepareToPlay` (grown only in `prepareToPlay`, never in `processBlock`) and a `juce::SpinLock` with `ScopedTryLockType` inside `renderMixInto` to mix cleanly into `destBuffer` with zero audio-thread allocations.
  - Track `positionSec` / `durationSec` atomically; auto-stop cleanly when reaching end of non-looping clip.
  - Enhance `MidiDemoPlayer` with `tempoBpm` (default 110.0, scaling time advance `blockDurSec * (tempoBpm / 110.0)`), `looping` flag, `buildPadPreviewForBank`, `customDisplayName`, and `clearCustomMidi()`.

- [ ] **Step 4: Build & run `VLTSadalarasTests`**
  - Expected: exit code 0, all Task 1-3 tests PASS.

---

### Task 4: Processor Integration — Unified Demo Picker, Live Session Audition, Individual Variation Replace/Delete, Preset Context & User Settings

**Files:**
- Modify: `D:\VLT Sadalaras\Source\PresetManager.h`
- Modify: `D:\VLT Sadalaras\Source\PresetManager.cpp`
- Modify: `D:\VLT Sadalaras\Source\PluginProcessor.h`
- Modify: `D:\VLT Sadalaras\Source\PluginProcessor.cpp`

**Interfaces:**
- Consumes: `AudioDemoPlayer.h`, `MidiDemoPlayer.h`, `SampleBank.h`, `SessionTemplate.h`
- Produces on `VLTSadalarasAudioProcessor`:
  - `enum class DemoSourceKind { AudioFile, PadPreview, AdaptiveMidi, ExternalMidi };`
  - `struct DemoSourceItem { DemoSourceKind kind; juce::String label; juce::String group; juce::File file; bool missing = false; };`
  - `std::vector<DemoSourceItem> getAvailableDemoSources() const;` (rescans Sesi `DEMO` rows, `Recordings/` folders, active bank pad variations live!)
  - `void selectDemoAudioFile(const juce::File& file, bool autoStart = true);`
  - `void selectDemoPadPreview(bool autoStart = true);`
  - `void selectDemoAdaptiveMidi(bool autoStart = true);`
  - `bool loadExternalMidiDemo(const juce::File& midiFile);`
  - `void toggleDemoPlayback();` (replaces/wraps `toggleMidiDemo()`, plays selected AudioFile, PadPreview, AdaptiveMidi, or ExternalMidi; if nothing explicitly chosen yet and a valid Sesi `DEMO` recording exists, defaults to it!)
  - `void stopAllDemoAndPreview();`
  - `bool isAnyDemoPlaying() const noexcept;`
  - `bool isAudioDemoPlaying() const noexcept;`
  - `juce::String getActiveDemoLabel() const;`
  - `juce::String getActiveDemoSourceKey() const;` (for checkmark in popup menu)
  - `float getAudioDemoProgress() const noexcept;`
  - `double getAudioDemoPositionSec() const noexcept;`
  - `double getAudioDemoDurationSec() const noexcept;`
  - `void setDemoLooping(bool shouldLoop);` / `bool isDemoLooping() const noexcept;`
  - `void setDemoTempoBpm(double bpm);` / `double getDemoTempoBpm() const noexcept;`
  - `juce::String toggleSessionPreviewAudio(const juce::File& audioFile);` / `void stopSessionPreviewAudio();` / `bool isSessionPreviewPlaying() const noexcept;` / `juce::File getSessionPreviewFile() const;`
  - `juce::String removeVariationFromSlot(int slotIndex, int variationIndex);` (last-variation archival-safe rule + Undo!)
  - `juce::String replaceVariationInSlot(int slotIndex, int variationIndex, const juce::File& newAudioFile);` (with Undo + instant live reload!)
  - `juce::File getRecordingsDirectory() const;` (writable `Documents/VLT Sadalaras/Recordings` fallback to AppData, plus reads library `Recordings`)
  - `static juce::File getUserSettingsFile();` + `bool shouldAutoShowTutorial() const;` + `void setTutorialCompleted(bool completed);`
  - `PresetManager::savePreset(file, activePadOrder, lainnyaAlat)` and `loadPreset(file, outPadOrder, outHasPadOrder, outLainnyaAlat, outHasLainnyaAlat)` preserving user layout when loading old/factory presets.

- [ ] **Step 1: Update `PresetManager.h` and `PresetManager.cpp`**
  - Add optional extra properties `activeInstrumentPadOrder` and `lainnyaAlat` on XML root when saving; on load, read them only if present (`hasAttribute`) so factory and older `.xml` presets never overwrite the user's current `padOrder` or `lainnyaAlat`.

- [ ] **Step 2: Integrate `AudioDemoPlayer` (demo + session audition) and live refresh into `PluginProcessor.h` and `PluginProcessor.cpp`**
  - Add `juce::TimeSliceThread demoReadThread { "SadalarasDemoReader" };`, `AudioDemoPlayer audioDemoPlayer { demoReadThread };`, and `AudioDemoPlayer sessionPreviewPlayer { demoReadThread };`. Start `demoReadThread` in constructor, stop in destructor.
  - Wire `prepareToPlay` and `releaseResources` for both `AudioDemoPlayer` instances.
  - Update `processBlock`:
    - Run `samplerEngine` + Tone Color + EQ + Warmth + Reverb + Pan.
    - Record `Rekam .WAV` (`threadedWriter`) from the sampler/instrument signal BEFORE mixing dry Demo/Preview audio (so `Rekam .WAV` captures clean instrument performance, not playback of a Demo track!).
    - Mix `audioDemoPlayer.renderMixInto(buffer)` and `sessionPreviewPlayer.renderMixInto(buffer)` post-FX (dry), THEN apply `gainSmoothed` (Master Gain) and update `outputLevelL/R` and `scopeBuffer` so Master Gain, Stereo Meter, and Oscilloscope respond accurately to Demo & Sesi Excel preview audio!
  - Implement mutual exclusivity: starting `audioDemoPlayer` stops `demoPlayer` (MIDI) and `sessionPreviewPlayer`; starting `demoPlayer` stops `audioDemoPlayer` and `sessionPreviewPlayer`; starting `sessionPreviewPlayer` stops both Demo players.
  - Implement `getAvailableDemoSources()` scanning live on every call:
    1. All `samplingSession.rows` with `instrumen.trim().equalsIgnoreCase("DEMO")`.
    2. All audio files (`SampleBankLoader::getAudioWildcard()`) in `libraryRoot/Recordings` and `getRecordingsDirectory()`.
    3. Active bank slots' loaded `variations` (via `variation->sourceFile`).
  - When `stopRecordingWav()` finishes, ensure writer flushes/closes immediately and save the recorded file path as `lastRecordedWavFile` so it appears immediately in Demo sources and can be selected/played right away with zero restart.
  - Implement `removeVariationFromSlot(int slotIndex, int variationIndex)` and `replaceVariationInSlot(int slotIndex, int variationIndex, const juce::File& newFile)` with `captureSnapshot()` + `commitPadEdit()` (so `Ctrl/Cmd+Z` undoes cleanly and `reloadActiveBank()` refreshes immediately!). Follow the archival safety rule: if removing a variation leaves the pad with 0 session rows, clear only `row.wavPath` instead of deleting the row.
  - Implement `getUserSettingsFile()`, `shouldAutoShowTutorial()`, and `setTutorialCompleted(bool)` storing `tutorialDone` in `<AppData>/VLT Sadalaras/settings.xml`.
  - In `reloadActiveBank()`, pass custom alat display name to `demoPlayer` when on `Lainnya`, rebuild Adaptive MIDI / Pad Preview automatically when switching instrument/laras, while keeping an explicitly selected `AudioFile` Demo untouched.

- [ ] **Step 3: Compile full Release target to verify clean C++17 build with zero warnings**
  - Run: `cmake --build "D:\VLT Sadalaras\build" --config Release --parallel`
  - Expected: exit code 0, zero errors.

---

### Task 5: Responsive `LarasKeyboardComponent`, Enhanced `VariationPanel`, and `InstrumentDisplay` (Live Pad Highlight, `+ Pad`, Variation Context Menu, Demo Progress & `Lainnya` Illustration)

**Files:**
- Modify: `D:\VLT Sadalaras\Source\LarasKeyboard.h`
- Modify: `D:\VLT Sadalaras\Source\LarasKeyboard.cpp`
- Modify: `D:\VLT Sadalaras\Source\VariationPanel.h`
- Modify: `D:\VLT Sadalaras\Source\VariationPanel.cpp`
- Modify: `D:\VLT Sadalaras\Source\InstrumentDisplay.h`
- Modify: `D:\VLT Sadalaras\Source\InstrumentDisplay.cpp`

**Interfaces:**
- Consumes: `SampleBank.h`, `InstrumentModel.h`, `SadalarasPalette.h`
- Produces:
  - `LarasKeyboardComponent`:
    - Live MIDI/Demo highlight (`isPressed = (i == pressedSlotIndex) || keyboardState.isNoteOn(1, slot.midiNote)`), plus `bool hasActiveMidiNotes() const;` for editor repaint check.
    - Adaptive 1/2/3 rows for up to 24 non-Laras pads, and scrollable viewport support (`std::function<void()> onAddPadClicked` or integrated clean layout) when pads exceed 24 so pads never squish.
    - Adaptive shortcut hint (`Shift` + seret / panah) and tooltip text (`juce::SettableTooltipClient`).
  - `VariationPanel`:
    - `std::function<void()> onAddPadClicked;` (visible `+ Pad` button in top bar)
    - `std::function<void(int midiNote, int variationIndex)> onVariationContextMenu;` (right-click on `V1`/`V2`... buttons)
    - Tooltips on all buttons (`+ Pad`, `< Geser`, `Geser >`, `Susun Pad`, `Reset`, and each `V1..V10` showing filename + right-click hint).
    - Professional Indonesian headers/subtexts.
  - `InstrumentDisplay`:
    - `void setDemoPlaybackStatus(bool playing, const juce::String& demoTitle, float progressNorm, double posSec, double durSec);` (draws a subtle bronze progress bar & `Memutar Demo: <Nama> (00:12 / 00:34)` banner cleanly without overlapping the photo or footer).
    - `case InstrumentId::Lainnya:` vector fallback illustration in `drawFallbackIllustration`.
    - Professional Indonesian placeholder caption (`"Ilustrasi bawaan (ganti foto lewat Rekaman... > Ganti Foto Instrumen)"`) and tooltip support (`juce::SettableTooltipClient`).

- [ ] **Step 1: Upgrade `LarasKeyboard.h` / `LarasKeyboard.cpp`**
  - Add `public juce::SettableTooltipClient` inheritance so hovering the pad board shows helpful usage guidance.
  - Update `paint()` to light up pads whenever `keyboardState.isNoteOn(1, slot.midiNote)` is true, plus add `uint32_t computeActiveNoteMask() const` so `PluginEditor::timerCallback()` only repaints the keyboard when live note states change.
  - Support 1, 2, or 3 rows automatically for non-Laras instruments (`count <= 8` -> 1 row, `count <= 16` -> 2 rows, `count > 16` -> 3 rows; if `count > 24`, support scrolling inside `LarasKeyboardComponent` via mouse wheel / vertical offset or `Viewport` wrapper in `PluginEditor`).
  - Refine Indonesian copy (`"Seret berkas audio ke sini"`, `"Geser urutan pad: tahan Shift lalu seret, atau Shift + panah kiri/kanan"`).

- [ ] **Step 2: Upgrade `VariationPanel.h` / `VariationPanel.cpp`**
  - Add `juce::TextButton addPadButton { "+ Pad" };` always visible on the top bar with tooltip `"Buat pad baru dari satu atau beberapa berkas audio (.wav, .aif, .flac)"`.
  - Add right-click support on each `V1`..`V10` button (using a small `VariationButton` subclass forwarding right-click to `onVariationContextMenu(midi, i)`), with tooltip showing `"<nama berkas> (klik kiri: putar, klik kanan: ganti / hapus variasi)"`.
  - Standardize Indonesian strings (`"RUANG VARIASI BUNYI"`, `"Klik nada atau pad di bawah untuk melihat variasi bunyi"`, `"Belum ada berkas audio untuk pad ini"`).

- [ ] **Step 3: Upgrade `InstrumentDisplay.h` / `InstrumentDisplay.cpp`**
  - Add `public juce::SettableTooltipClient`.
  - Add `setDemoPlaybackStatus(...)` and render a clean compact Demo bar inside the stage frame bottom (only when Demo is playing) showing title, formatted `mm:ss / mm:ss` (for audio) or `Demo MIDI`, and a thin bronze progress bar.
  - Add `case InstrumentId::Lainnya:` vector illustration (stylized traditional resonance motif + acoustic bars).
  - Replace `"PLACEHOLDER ILUSTRASI (taruh Assets/images/...)"` with `"Ilustrasi bawaan (ganti foto lewat menu Rekaman...)"` and standardize all status labels in Indonesian.

- [ ] **Step 4: Compile Release target to verify clean build**
  - Run: `cmake --build "D:\VLT Sadalaras\build" --config Release --parallel`
  - Expected: exit code 0.

---

### Task 6: Interactive Spotlight Guide (`TutorialOverlay`) & Full `PluginEditor` Integration (Tooltips, Header `Panduan` + Demo Picker, Professional Indonesian Copy, Live Reload)

**Files:**
- Create: `D:\VLT Sadalaras\Source\TutorialOverlay.h`
- Create: `D:\VLT Sadalaras\Source\TutorialOverlay.cpp`
- Modify: `D:\VLT Sadalaras\Source\PluginEditor.h`
- Modify: `D:\VLT Sadalaras\Source\PluginEditor.cpp`
- Modify: `D:\VLT Sadalaras\CMakeLists.txt`

**Interfaces:**
- Consumes: `PluginProcessor.h`, `InstrumentDisplay.h`, `LarasKeyboard.h`, `VariationPanel.h`, `StudioMeters.h`, `SadalarasPalette.h`
- Produces:
  - `class TutorialOverlay final : public juce::Component`:
    - `struct Step { juce::String title; juce::String body; juce::String tip; std::function<juce::Rectangle<int>()> targetBounds; };`
    - `void start(std::vector<Step> steps, bool autoShownOnFirstRun);`
    - `std::function<void(bool dontShowAgain)> onFinished;`
    - Full keyboard support (`Escape` closes, `Left`/`Right` or `Enter` navigates steps).
  - `VLTSadalarasAudioProcessorEditor`:
    - `juce::TooltipWindow tooltipWindow { this, 450 };`
    - Header controls: `presetBox`, `savePresetButton`, `slendroButton`, `pelogButton`, `demoButton` + `demoMenuButton ("v")`, `sessionButton`, `reloadButton ("Muat Ulang")`, `folderButton ("Rekaman...")`, `guideButton ("Panduan")`.
    - Minimum width adjusted cleanly (`940 x 660` min `920 x 620`) so every header button fits with zero clipping.
    - 100% tooltip coverage across all buttons, dropdowns, 15 rotary knobs, meters, display, pitch wheel, variation panel, and pad board.
    - Instant UI + bank refresh after `Rekam .WAV` stops, after adding/replacing/removing variations or pads, and on `Muat Ulang`.

- [ ] **Step 1: Create `Source/TutorialOverlay.h` and `Source/TutorialOverlay.cpp` and register in `CMakeLists.txt`**
  - Implement translucent dark scrim with cutout spotlight around `targetBounds()` + bronze highlight border.
  - Auto-position the explanation card (below target if space permits, else above, clamped safely inside editor bounds) with step counter (`Langkah 1 dari 8`), clear Indonesian title, body, practical tip, `"Jangan tampilkan otomatis lagi"` toggle checkbox, and buttons: `Sebelumnya`, `Lanjut` / `Selesai`, `Lewati`.
  - Support `Esc`, `Left`, `Right`, `Enter` keys.

- [ ] **Step 2: Upgrade `PluginEditor.h` and `PluginEditor.cpp`**
  - Add `juce::TooltipWindow tooltipWindow { this, 450 };` (using `SadalarasLookAndFeel`).
  - Add `demoMenuButton` (vector chevron next to `DEMO`, opening `showDemoMenu()`), `guideButton` (`"Panduan"`, opening menu: *Mulai Tur Interaktif (14 Langkah)* and *Ringkasan Pintasan Papan Ketik*), and `TutorialOverlay tutorialOverlay`.
  - Implement `showDemoMenu()`:
    - Section 1: **Rekaman Demo (Sesi Excel)** (each row with `INSTRUMEN == DEMO`, checkmark if selected, warning suffix if missing).
    - Section 2: **Rekaman Tersimpan (`Recordings/`)** (live scan of all recordings including just-recorded `Rekam .WAV` files!).
    - Section 3: **Rekaman Pad Instrumen Aktif** (sub-menu listing loaded pad audio files + **"Pratinjau Semua Pad Terisi"**).
    - Section 4: **Demo MIDI** (*Pola Demo MIDI Bawaan*, sub-menu **Tempo Demo (BPM)**: 70 / 90 / 110 / 130 / 150 BPM, and *Muat Berkas MIDI (.mid)...*).
    - Section 5: **Ulangi Demo (Loop)** toggle + **Pilih Berkas Audio Demo...** (FileChooser `.wav;*.aif;*.aiff;*.flac`, immediately selects & plays!).
  - Implement `showVariationMenu(int midiNote, int variationIndex)` wired to `variationPanel.onVariationContextMenu`:
    - *Putar Variasi Ini*
    - *Ganti Berkas Audio Variasi Ini...* (calls `replaceVariationInSlot` + instant refresh + toast)
    - *Hapus Variasi Ini dari Sesi* (confirmation + calls `removeVariationFromSlot` + instant refresh + undo hint toast)
    - *Tampilkan Berkas di Folder* (`sourceFile.revealToUser()`)
  - Wire `variationPanel.onAddPadClicked` to immediately pick audio files and create new pads via `handleFilesDropped(-1, files)`.
  - Add comprehensive professional Indonesian tooltips to **every single control** (including all 9 instrument buttons, preset box, save preset, slendro/pelog, demo/demoMenu, session, reload, folder, guide, tabs, voice badge, variationBox, velCurveBox, pitet, velLayer, loadMidi, recordWav, all 15 sliders with double-click-to-reset instructions, pitchWheel, stereoMeter, adsrCurve, instrumentDisplay, larasKeyboard).
  - Standardize all UI labels & messages to professional Indonesian (adaptive `Ctrl` vs `Cmd` via `#if JUCE_MAC`).
  - Trigger `startTutorial(true)` asynchronously via `juce::MessageManager::callAsync` if `audioProcessor.shouldAutoShowTutorial()` is true.
  - Update `timerCallback()` to sync live `larasKeyboard` highlight mask, `instrumentDisplay.setDemoPlaybackStatus(...)`, `demoButton` text (`HENTI` / `DEMO`), and `recordWavButton` (`HENTI REKAM` / `REKAM .WAV`). When `toggleWavRecording()` stops a recording, immediately show a toast notifying that the new recording is ready in the Demo list without restarting!

- [ ] **Step 3: Compile Release target**
  - Run: `cmake --build "D:\VLT Sadalaras\build" --config Release --parallel`
  - Expected: exit code 0, zero errors/warnings.

---

### Task 7: `SessionEditorWindow` Upgrade — Live Audio Preview (`Putar / Henti`), Multi-Format Picker, Full Tooltips, Undo for `Rapikan Bahasa`, & Instant Live Sync

**Files:**
- Modify: `D:\VLT Sadalaras\Source\SessionEditorWindow.h`
- Modify: `D:\VLT Sadalaras\Source\SessionEditorWindow.cpp`
- Modify: `D:\VLT Sadalaras\Source\PluginEditor.cpp` (wire preview callbacks in `openSessionEditor()`)

**Interfaces:**
- Consumes: `PluginProcessor.h`, `SampleBank.h`, `SessionTemplate.h`
- Produces:
  - `SessionEditorContent` callbacks:
    - `std::function<juce::String(const juce::File&)> onTogglePreviewAudio;`
    - `std::function<void()> onStopPreviewAudio;`
    - `std::function<bool()> isPreviewAudioPlaying;`
  - `SessionEditorWindow` constructor accepts optional preview callbacks and stops preview cleanly in `closeButtonPressed()`.
  - `juce::TooltipWindow tooltipWindow { this, 450 };` inside `SessionEditorContent` with 100% tooltip coverage across all buttons, dropdown, search box, and 9 field editors.
  - Snapshot-based `Undo` stack (`std::vector<std::vector<SamplingSessionRow>> undoHistory`) supporting BOTH row deletion AND `Rapikan Bahasa`.

- [ ] **Step 1: Upgrade `SessionEditorWindow.h` and `SessionEditorWindow.cpp`**
  - Add `juce::TooltipWindow tooltipWindow { this, 450 };`.
  - Add `juce::TextButton previewWavButton { "Putar" };` next to `pickWavButton { "Pilih Audio..." }` in bottom row 3 (`r3`).
  - On `previewWavButton.onClick`: resolve selected row's `wavPath` via `SampleBankLoader::resolveWavPath(...)`; if empty or missing, show clear Indonesian message in `statusLabel`; otherwise invoke `onTogglePreviewAudio(file)`. Refresh button label (`"Henti"` vs `"Putar"`) in timer/click.
  - Update `addRecordings()` and `assignWavToSelectedRow()` FileChoosers to use `SampleBankLoader::getAudioWildcard()` (`*.wav;*.aif;*.aiff;*.flac`), and immediately call `notifyChanged(true)` when a file is assigned via `assignWavToSelectedRow()` so pads & Demo list update **instantly** without closing Sesi Excel!
  - Replace single `lastDeleted` with `undoHistory` (up to 20 snapshots of `session.rows`) used by both `deleteSelectedRow()` and `normalizeLanguageAction()`, and call `notifyChanged(true)` in `normalizeLanguageAction()`.
  - Standardize every button label and message (`Impor Excel`, `Simpan`, `Simpan Sebagai...`, `Rapikan Bahasa`, `+ Baris`, `+ Rekaman`, `Duplikat`, `Hapus`, `Urungkan`, `Pilih Audio...`, `Putar` / `Henti`, `"Berkas Audio"`).
  - Add clear Indonesian tooltips to every button, filter, search box, and all 9 inline editor fields.

- [ ] **Step 2: Wire Sesi Excel preview callbacks in `PluginEditor::openSessionEditor()`**
  - Pass `[this](const juce::File& f) { return audioProcessor.toggleSessionPreviewAudio(f); }`, `[this]() { audioProcessor.stopSessionPreviewAudio(); }`, `[this]() { return audioProcessor.isSessionPreviewPlaying(); }`.

- [ ] **Step 3: Compile Release target**
  - Run: `cmake --build "D:\VLT Sadalaras\build" --config Release --parallel`
  - Expected: exit code 0.

---

### Task 8: Documentation Alignment (`PANDUAN.md`, `README.md`, `TEMPLATE_SESI_SAMPLING.csv`), Full Build + Headless Test + Live Standalone Launch Verification, and Antislop Mode 2 Audit

**Files:**
- Modify: `D:\VLT Sadalaras\PANDUAN.md`
- Modify: `D:\VLT Sadalaras\README.md`
- Modify: `D:\VLT Sadalaras\Sessions\TEMPLATE_SESI_SAMPLING.csv`
- Create: `D:\VLT Sadalaras\anti-slop\audit-002-2026-12-13.md`

- [ ] **Step 1: Update `PANDUAN.md`, `README.md`, and `Sessions/TEMPLATE_SESI_SAMPLING.csv`**
  - Align instrument names (`Kenong / Kethuk`), document the new `Panduan` interactive tour, Tooltip support, unified `DEMO` picker (audio recordings + pad preview + MIDI BPM), `+ Pad` button, individual variation replace/delete, Sesi Excel `Putar / Henti` preview, multi-format `.wav/.aif/.aiff/.flac` support, and Windows + macOS shortcuts (`Ctrl` / `Cmd`). Ensure zero em dashes and professional Indonesian spelling throughout.

- [ ] **Step 2: Run full Release build & headless unit test suite**
  - Run: `cmake --build "D:\VLT Sadalaras\build" --config Release --parallel`
  - Run: `"D:\VLT Sadalaras\build\VLTSadalarasTests_artefacts\Release\VLTSadalarasTests.exe"`
  - Expected: Build exit 0 (Standalone `.exe`, `VST3`, and `VLTSadalarasTests.exe` all built cleanly) and `VLTSadalarasTests.exe` exit 0 with all tests passing.

- [ ] **Step 3: Launch and smoke-verify Standalone `VLT Sadalaras.exe` & verify cross-platform macOS safety**
  - Audit all modified/created files in `Source/` to confirm zero Windows-only includes, zero raw `Ctrl` strings without `#if JUCE_MAC`, and every new file is listed in `CMakeLists.txt`.
  - Launch `D:\VLT Sadalaras\build\VLTSadalaras_artefacts\Release\Standalone\VLT Sadalaras.exe` briefly to verify clean startup with zero crash/assertion, then stop cleanly.

- [ ] **Step 4: Run Antislop Mode 2 (After) Audit**
  - Read the final modified UI/copy files against `antislop` rules (`R-01` to `R-38`) and write a numbered findings report to `D:\VLT Sadalaras\anti-slop\audit-002-2026-12-13.md` with priorities (`HIGH` / `MEDIUM` / `LOW`), without modifying code until the user selects which finding numbers to fix.
