#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include "SampleBank.h"
#include "SamplerEngine.h"
#include "SessionTemplate.h"
#include "AlatPackageSpec.h"
#include "AudioDemoPlayer.h"
#include "MidiDemoPlayer.h"
#include "PianoKeyboardGeometry.h"
#include "PluginProcessor.h"
#include "TutsColourRule.h"
#include "TimeStretch.h"
#include <cmath>
#include <iostream>

namespace
{
    int gFailures = 0;

    void expect(bool cond, const juce::String& message)
    {
        if (!cond)
        {
            std::cerr << "[FAIL] " << message << "\n";
            ++gFailures;
        }
    }

    bool writeTestAudioFile(const juce::File& file, bool asAiff, double sampleRate = 44100.0, double seconds = 0.25)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        const int numSamples = static_cast<int>(sampleRate * seconds);
        juce::AudioBuffer<float> buf(2, numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            const float v = 0.4f * std::sin(2.0f * juce::MathConstants<float>::pi * 440.0f
                                          * static_cast<float>(i) / static_cast<float>(sampleRate));
            buf.setSample(0, i, v);
            buf.setSample(1, i, v);
        }

        std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());
        if (stream == nullptr || !stream->openedOk())
            return false;

        std::unique_ptr<juce::AudioFormat> fmt;
        if (asAiff)
            fmt = std::make_unique<juce::AiffAudioFormat>();
        else
            fmt = std::make_unique<juce::WavAudioFormat>();

        std::unique_ptr<juce::AudioFormatWriter> writer(
            fmt->createWriterFor(stream.get(), sampleRate, 2, 16, {}, 0));
        if (writer == nullptr)
            return false;

        stream.release();
        return writer->writeFromAudioSampleBuffer(buf, 0, numSamples);
    }

    void testSampleBankMultiFormatAndSourceTracking()
    {
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("vlt_sadalaras_test_t1_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()));
        root.createDirectory();

        const auto wavFile  = root.getChildFile("Samples/common/kendang/dung/dung_disk.wav");
        const auto aiffFile = root.getChildFile("Samples/common/kendang/tak/tak_disk.aiff");
        const auto sessAiff = root.getChildFile("Recordings/kendang_sesi.aiff");

        expect(writeTestAudioFile(wavFile, false), "write test wav");
        expect(writeTestAudioFile(aiffFile, true), "write test aiff");
        expect(writeTestAudioFile(sessAiff, true), "write session aiff");

        expect(SampleBankLoader::isSupportedAudioFile(wavFile), "wav supported");
        expect(SampleBankLoader::isSupportedAudioFile(aiffFile), "aiff supported");
        expect(SampleBankLoader::getAudioWildcard().containsIgnoreCase("*.flac"), "wildcard includes flac");

        std::map<juce::String, juce::File> nameIndex;
        bool indexBuilt = false;
        const auto resolved = SampleBankLoader::resolveWavPath("kendang_sesi.aiff", root, nullptr, nameIndex, indexBuilt);
        expect(resolved == sessAiff, "resolveWavPath resolves .aiff by filename without appending .wav");

        SamplingSession session;
        session.sessionTitle = "TEST";
        SamplingSessionRow r;
        r.no = "1";
        r.instrumen = "KENDANG";
        r.laras = "Non-Laras";
        r.teknikArtikulasi = "Tak";
        r.wavPath = "kendang_sesi.aiff";
        session.rows.push_back(r);

        SampleBankLoader loader;
        auto bank = loader.loadBank(root, InstrumentId::Kendang, Laras::Slendro, &session);
        expect(bank != nullptr, "bank loaded");
        expect(bank->totalAudioFiles == 3, "loaded 1 wav + 2 aiff = 3 total audio files");
        expect(bank->failedAudioFiles == 0, "zero failed audio files");

        bool sawDiskAiff = false;
        bool sawSessionAiff = false;
        for (const auto& slot : bank->slots)
        {
            for (const auto& var : slot.variations)
            {
                if (var->sourceFile == aiffFile && var->sessionRowIndex == -1)
                    sawDiskAiff = true;
                if (var->sourceFile == sessAiff && var->sessionRowIndex == 0)
                    sawSessionAiff = true;
            }
        }
        expect(sawDiskAiff, "disk aiff tracks sourceFile and sessionRowIndex == -1");
        expect(sawSessionAiff, "session aiff tracks sourceFile and sessionRowIndex == 0");

        root.deleteRecursively();
    }

    void testNormalizeProfessionalLanguagePreservesArchiveAndFixesTypos()
    {
        SamplingSession s;
        s.sessionTitle = "  DATA   SAMPLING  GAMELAN  ";

        SamplingSessionRow r1;
        r1.no = "1";
        r1.instrumen = "Kendhang";
        r1.laras = "non laras";
        r1.motifRagam = "obyog";
        r1.teknikArtikulasi = "  Dung  ";
        r1.keterangan = "ditabuh  (pithet)tidak  lama , 50 milisecond";
        r1.mic = "1x shure SM 58 (dinamic) / kondenser";
        r1.player = "  Budi  ";
        s.rows.push_back(r1);

        SamplingSessionRow r2;
        r2.no = "2";
        r2.instrumen = "KEMPUL";
        r2.laras = "t = B";
        r2.motifRagam = "ponoragan";
        r2.teknikArtikulasi = "Kempul Penuh";
        r2.keterangan = "frekuensi 440 hz dan 2 khz , +3 db";
        r2.mic = "kondensor ribbon";
        r2.player = "Sari";
        s.rows.push_back(r2);

        SamplingSessionRow r3;
        r3.no = "3";
        r3.instrumen = "KETHUK";
        r3.laras = "Slendro / Pelog";
        r3.motifRagam = "Umum";
        r3.teknikArtikulasi = "Kethuk";
        r3.keterangan = "pukulan pithet pendek";
        r3.mic = "Shure SM 57";
        r3.player = "Ani";
        s.rows.push_back(r3);

        SamplingSessionRow r4;
        r4.no = "4";
        r4.instrumen = "Selompret";
        r4.laras = "slendro";
        r4.motifRagam = "Ponoragan";
        r4.teknikArtikulasi = "2_1";
        r4.keterangan = "tiupan panjang";
        r4.mic = "Shure SM58";
        r4.player = "Dwi";
        s.rows.push_back(r4);

        const int changed = SessionTemplateIO::normalizeProfessionalLanguage(s);
        expect(changed > 0, "normalizeProfessionalLanguage reports changes");
        expect(s.sessionTitle == "DATA SAMPLING GAMELAN", "title spacing collapsed");

        expect(s.rows[0].instrumen == "KENDANG", "Kendhang -> KENDANG, got: " + s.rows[0].instrumen);
        expect(s.rows[0].laras == "Non-Laras", "non laras -> Non-Laras, got: " + s.rows[0].laras);
        expect(s.rows[0].motifRagam == "Obyog", "obyog -> Obyog, got: " + s.rows[0].motifRagam);
        expect(s.rows[0].keterangan == "Ditabuh (pitet) tidak lama, 50 ms",
               "keterangan normalized cleanly, got: " + s.rows[0].keterangan);
        expect(s.rows[0].mic == "1x Shure SM58 (Dynamic) / Condenser",
               "mic normalized cleanly, got: " + s.rows[0].mic);

        expect(s.rows[1].instrumen == "KEMPUL", "KEMPUL preserved for archiving");
        expect(s.rows[1].laras == "t = B", "tuning t = B preserved for archiving");
        expect(s.rows[1].motifRagam == "Ponoragan", "ponoragan -> Ponoragan");
        expect(s.rows[1].keterangan == "Frekuensi 440 Hz dan 2 kHz, +3 dB",
               "audio units normalized, got: " + s.rows[1].keterangan);
        expect(s.rows[1].mic == "Condenser Ribbon", "kondensor ribbon -> Condenser Ribbon, got: " + s.rows[1].mic);

        expect(s.rows[2].instrumen == "KETHUK", "KETHUK preserved for archiving");
        expect(s.rows[2].laras == "Slendro / Pelog", "Slendro / Pelog preserved");
        expect(s.rows[2].keterangan == "Pukulan pitet pendek", "pithet -> pitet, got: " + s.rows[2].keterangan);
        expect(s.rows[2].mic == "Shure SM57", "SM 57 -> SM57, got: " + s.rows[2].mic);

        expect(s.rows[3].instrumen == "SLOMPRET", "Selompret -> SLOMPRET, got: " + s.rows[3].instrumen);
        expect(s.rows[3].laras == "Slendro", "slendro -> Slendro, got: " + s.rows[3].laras);

        // Indonesian decimal commas must never get a space inserted
        SamplingSession decSession;
        SamplingSessionRow dr;
        dr.keterangan = "durasi 0,5 detik, jarak 1,25 meter,redaman cepat";
        decSession.rows.push_back(dr);
        SessionTemplateIO::normalizeProfessionalLanguage(decSession);
        expect(decSession.rows[0].keterangan == "Durasi 0,5 detik, jarak 1,25 meter, redaman cepat",
               "decimal commas preserved, got: " + decSession.rows[0].keterangan);
    }

    void testAudioDemoPlayerStreamsAndHandlesMissingFile()
    {
        juce::TimeSliceThread readThread("TestDemoReader");
        readThread.startThread();

        AudioDemoPlayer player(readThread);
        player.prepareToPlay(44100.0, 512);

        juce::String err;
        const auto missingFile = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                     .getChildFile("nonexistent_sadalaras_999.wav");
        expect(!player.loadAudioFile(missingFile, err),
               "missing file returns false");
        expect(err.isNotEmpty(), "missing file provides error text");
        expect(!player.isPlaying(), "not playing after failed load");

        const auto tmp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("vlt_demo_test_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()) + ".wav");
        expect(writeTestAudioFile(tmp, false, 48000.0, 0.35), "write 48kHz test wav");

        err.clear();
        expect(player.loadAudioFile(tmp, err), "load valid wav ok: " + err);
        expect(player.hasLoadedFile(), "hasLoadedFile true");
        expect(player.getDurationSeconds() > 0.30 && player.getDurationSeconds() < 0.40,
               "duration around 0.35s");
        player.setLooping(false);
        expect(player.start(), "start playback ok");
        expect(player.isPlaying(), "isPlaying true after start");

        juce::Thread::sleep(40);

        juce::AudioBuffer<float> mix(2, 512);
        float maxEnergy = 0.0f;
        bool sawMidProgress = false;
        for (int b = 0; b < 60; ++b)
        {
            mix.clear();
            player.renderMixInto(mix);
            maxEnergy = juce::jmax(maxEnergy, mix.getMagnitude(0, 0, mix.getNumSamples()));
            const float prog = player.getProgressNormalized();
            if (prog > 0.1f && prog < 0.95f)
                sawMidProgress = true;
            if (!player.isPlaying())
                break;
            juce::Thread::sleep(2);
        }

        expect(maxEnergy > 0.05f, "rendered non-zero streamed audio energy");
        expect(sawMidProgress, "progress advanced smoothly during playback");
        expect(!player.isPlaying(), "stopped automatically at end when not looping");

        // Regression test (Critical #3): calling start() again without reloading must replay non-zero audio from 0
        expect(player.start(), "restart playback without reloading");
        juce::Thread::sleep(40);
        float replayEnergy = 0.0f;
        for (int b = 0; b < 40 && player.isPlaying(); ++b)
        {
            mix.clear();
            player.renderMixInto(mix);
            replayEnergy = juce::jmax(replayEnergy, mix.getMagnitude(0, 0, mix.getNumSamples()));
            juce::Thread::sleep(2);
        }
        expect(replayEnergy > 0.05f, "replaying without reload renders non-zero audio");

        // Regression test (Critical #1): replacing loaded audio repeatedly must not UAF/crash
        for (int k = 0; k < 3; ++k)
        {
            expect(player.loadAudioFile(tmp, err), "reload valid wav cleanly");
            player.setLooping(k == 1);
            expect(player.start(), "start after reload");
            juce::Thread::sleep(15);
            mix.clear();
            player.renderMixInto(mix);
            player.stop();
        }

        player.releaseResources();
        readThread.stopThread(1000);
        tmp.deleteFile();
    }

    std::shared_ptr<LoadedInstrumentBank> makeTestBank(float startMs, PlaybackMode mode, int numSamples = 44100)
    {
        auto bank = std::make_shared<LoadedInstrumentBank>();
        bank->instrument = InstrumentId::Lainnya;
        bank->laras = Laras::Slendro;

        auto var = std::make_shared<SampleVariation>();
        var->fileName = "test_tone.wav";
        var->sampleRate = 44100.0;
        var->buffer.setSize(2, numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            const float v = 0.5f * std::sin(2.0f * juce::MathConstants<float>::pi * 330.0f
                                            * static_cast<float>(i) / 44100.0f);
            var->buffer.setSample(0, i, v);
            var->buffer.setSample(1, i, v);
        }

        SampleSlot slot;
        slot.midiNote = 48;
        slot.keyId = "test";
        slot.label = "Test";
        slot.startMs = startMs;
        slot.playbackMode = mode;
        slot.startOverridden = true;
        slot.modeOverridden = true;
        slot.variations.push_back(var);
        bank->slots.push_back(slot);
        bank->midiToSlotIndex[48] = 0;
        return bank;
    }

    void testSampleStartAndPlaybackModes()
    {
        SadalarasSamplerEngine engine;
        engine.prepareToPlay(44100.0);
        engine.updateParameters(0.001f, 0.05f, 0.8f, 0.02f,
                                VariationMode::RoundRobin, false, false, 0.0f, 0.0f);

        juce::AudioBuffer<float> out(2, 512);

        // Sample Start 200 ms: posisi baca awal harus 8820 sampel (+ kemajuan blok pertama).
        engine.setBank(makeTestBank(200.0f, PlaybackMode::Klasik));
        {
            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);
            const double pos = engine.getVoiceStartOffsetSamplesForTest(0);
            expect(pos >= 8820.0 && pos < 8820.0 + 700.0,
                   "Sample Start memulai baca di 200 ms; pos=" + juce::String(pos));

            juce::MidiBuffer off;
            off.addEvent(juce::MidiMessage::noteOff(1, 48), 0);
            engine.renderBlock(out, off);
            for (int b = 0; b < 30; ++b)
            {
                juce::MidiBuffer empty;
                engine.renderBlock(out, empty);
            }
            expect(engine.getActiveVoiceCount() == 0,
                   "Mode Klasik berhenti setelah note-off + release");
        }

        // Sample Start melebihi panjang sampel harus di-clamp ke srcLen - 128.
        engine.setBank(makeTestBank(5000.0f, PlaybackMode::Klasik, 4410));
        {
            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);
            const double pos = engine.getVoiceStartOffsetSamplesForTest(0);
            expect(pos >= static_cast<double>(4410 - 128) && pos < static_cast<double>(4410 - 128 + 600),
                   "Sample Start di-clamp ke srcLen - 128; pos=" + juce::String(pos));
            engine.allNotesOff();
        }

        // Mode One-Shot: note-off diabaikan, voice tetap aktif sampai sampel habis.
        engine.setBank(makeTestBank(0.0f, PlaybackMode::OneShot));
        {
            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);
            juce::MidiBuffer off;
            off.addEvent(juce::MidiMessage::noteOff(1, 48), 0);
            engine.renderBlock(out, off);
            for (int b = 0; b < 20; ++b)
            {
                juce::MidiBuffer empty;
                engine.renderBlock(out, empty);
            }
            expect(engine.getActiveVoiceCount() == 1,
                   "Mode One-Shot tetap berbunyi setelah note-off");
        }
    }

    // Kunci perbaikan: Awal Sampel harus berlaku juga lewat jalur GLOBAL
    // (slider AWAL SAMPEL), bukan hanya setelan per pad.
    void testSampleStartGlobalPathMovesReadPosition()
    {
        auto makeBank = [](int numSamples)
        {
            auto bank = makeTestBank(0.0f, PlaybackMode::Klasik, numSamples);
            // Tanpa setelan per pad: harus memakai default global.
            bank->slots[0].startOverridden = false;
            bank->slots[0].startMs = 0.0f;
            return bank;
        };

        juce::AudioBuffer<float> out(2, 512);

        {
            SadalarasSamplerEngine engine;
            engine.prepareToPlay(44100.0);
            engine.updateParameters(0.001f, 0.05f, 0.8f, 0.02f,
                                    VariationMode::RoundRobin, false, false, 0.0f, 0.0f, 1);
            engine.setBank(makeBank(44100));
            engine.setGlobalPlaybackDefaults(300.0f, false);

            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);

            const double pos = engine.getVoiceStartOffsetSamplesForTest(0);
            expect(pos >= 13230.0 && pos < 13230.0 + 700.0,
                   "Awal Sampel global memulai baca di 300 ms; pos=" + juce::String(pos));
            engine.allNotesOff();
        }

        // Setelan per pad harus menang atas default global.
        {
            SadalarasSamplerEngine engine;
            engine.prepareToPlay(44100.0);
            engine.updateParameters(0.001f, 0.05f, 0.8f, 0.02f,
                                    VariationMode::RoundRobin, false, false, 0.0f, 0.0f, 1);
            auto bank = makeBank(44100);
            bank->slots[0].startOverridden = true;
            bank->slots[0].startMs = 100.0f;
            engine.setBank(bank);
            engine.setGlobalPlaybackDefaults(300.0f, false);

            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);

            const double pos = engine.getVoiceStartOffsetSamplesForTest(0);
            expect(pos >= 4410.0 && pos < 4410.0 + 700.0,
                   "Setelan per pad menang atas default global (100 ms); pos=" + juce::String(pos));
            engine.allNotesOff();
        }

        // Awal Sampel harus berlaku juga saat Jaga Nada (WSOLA) aktif.
        {
            SadalarasSamplerEngine engine;
            engine.prepareToPlay(44100.0);
            engine.updateParameters(0.001f, 0.05f, 0.8f, 0.02f,
                                    VariationMode::RoundRobin, false, false, 0.0f, 0.0f, 1);
            auto bank = makeBank(44100 * 2);
            bank->slots[0].sourceBpm = 100.0;
            bank->slots[0].sourceBpmOverridden = true;
            bank->slots[0].stretchMode = TempoStretchMode::JagaNada;
            bank->slots[0].stretchModeOverridden = true;
            engine.setBank(bank);
            engine.setTempoBpm(150.0);
            engine.setGlobalPlaybackDefaults(250.0f, true);

            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);

            // Voice WSOLA: frame pertama harus mulai di 250 ms (11025 sampel), bukan 0.
            const double frameStart = engine.getVoiceFrameStartForTest(0);
            expect(frameStart >= 11025.0 - 1.0 && frameStart < 11025.0 + 700.0,
                   "Awal Sampel berlaku pada mode Jaga Nada; frame=" + juce::String(frameStart));
            engine.allNotesOff();
        }
    }

    // Rantai penuh: parameter "sampleStart" -> processBlock -> posisi baca voice.
    // Ini yang membuktikan slider AWAL SAMPEL benar-benar berpengaruh.
    void testTutsColourRuleAndTuningReference()
    {
        using K = TutsColourRule::Kategori;

        // Oktaf pertama (variasi) kuning, oktaf kedua (artikulasi) putih, selebihnya netral.
        expect(TutsColourRule::kategoriFor(1, 48, 48) == K::Variasi, "oktaf variasi diberi warna variasi");
        expect(TutsColourRule::kategoriFor(1, 55, 48) == K::Variasi, "masih oktaf variasi dalam 12 nada");
        expect(TutsColourRule::kategoriFor(2, 60, 48) == K::Artikulasi, "oktaf kedua diberi warna artikulasi");
        expect(TutsColourRule::kategoriFor(3, 72, 48) == K::Netral, "oktaf ketiga netral");
        expect(TutsColourRule::kategoriFor(0, 48, 48) == K::Artikulasi, "pad teknik selalu artikulasi");

        // Acuan A4 baku 440 Hz: A4 = 440,00 Hz, A5 = 880,00 Hz, C4 sekitar 261,63 Hz.
        expect(std::abs(TutsColourRule::noteFrequencyHz(69, 440.0) - 440.0) < 0.001, "A4 = 440 Hz");
        expect(std::abs(TutsColourRule::noteFrequencyHz(81, 440.0) - 880.0) < 0.001, "A5 = 880 Hz");
        expect(std::abs(TutsColourRule::noteFrequencyHz(60, 440.0) - 261.6256) < 0.01, "C4 = 261,63 Hz");
        expect(TutsColourRule::formatFrequency(440.0) == "440,00 Hz", "format frekuensi memakai koma desimal");
        expect(TutsColourRule::noteName(60) == "C3" || TutsColourRule::noteName(60) == "C4",
               "nama nada terisi: " + TutsColourRule::noteName(60));
    }

    // Pastikan pilihan Ormatis/Klasik/One-Shot pada jalur GLOBAL benar-benar dipakai.
    void testGlobalPlaybackModeOneShotAndKlasik()
    {
        auto makeBank = []()
        {
            auto bank = makeTestBank(0.0f, PlaybackMode::Klasik);
            bank->slots[0].modeOverridden = false;
            bank->slots[0].startOverridden = false;
            return bank;
        };

        juce::AudioBuffer<float> out(2, 512);

        // One-Shot global: note-off diabaikan.
        {
            SadalarasSamplerEngine engine;
            engine.prepareToPlay(44100.0);
            engine.updateParameters(0.001f, 0.05f, 0.8f, 0.02f,
                                    VariationMode::RoundRobin, false, false, 0.0f, 0.0f, 1);
            engine.setBank(makeBank());
            engine.setGlobalPlaybackDefaults(0.0f, true);

            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);
            juce::MidiBuffer off;
            off.addEvent(juce::MidiMessage::noteOff(1, 48), 0);
            engine.renderBlock(out, off);
            for (int b = 0; b < 20; ++b)
            {
                juce::MidiBuffer empty;
                engine.renderBlock(out, empty);
            }
            expect(engine.getActiveVoiceCount() == 1, "One-Shot global tetap berbunyi setelah note-off");
            engine.allNotesOff();
        }

        // Klasik global: note-off + release mematikan voice.
        {
            SadalarasSamplerEngine engine;
            engine.prepareToPlay(44100.0);
            engine.updateParameters(0.001f, 0.05f, 0.8f, 0.02f,
                                    VariationMode::RoundRobin, false, false, 0.0f, 0.0f, 1);
            engine.setBank(makeBank());
            engine.setGlobalPlaybackDefaults(0.0f, false);

            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            engine.renderBlock(out, on);
            juce::MidiBuffer off;
            off.addEvent(juce::MidiMessage::noteOff(1, 48), 0);
            engine.renderBlock(out, off);
            for (int b = 0; b < 30; ++b)
            {
                juce::MidiBuffer empty;
                engine.renderBlock(out, empty);
            }
            expect(engine.getActiveVoiceCount() == 0, "Klasik global berhenti setelah note-off");
        }
    }

    void testProcessorSampleStartChain()    {
        juce::ScopedJuceInitialiser_GUI juceInit;

        auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                        .getChildFile("vltTestStart_" + juce::String(juce::Random::getSystemRandom().nextInt(1000000)));
        auto samplesDir = root.getChildFile("Samples").getChildFile("common")
                              .getChildFile("kendang").getChildFile("test");
        expect(writeTestAudioFile(samplesDir.getChildFile("test_tone.wav"), false, 44100.0, 2.0),
               "write test wav for processor chain");

        {
            VLTSadalarasAudioProcessor proc;
            proc.setLibraryRoot(root);
            proc.reloadActiveBank();

            auto bank = proc.getActiveBankSnapshot();
            expect(bank != nullptr && !bank->slots.empty(), "bank loaded from temp library");
            if (bank != nullptr && !bank->slots.empty())
            {
                proc.prepareToPlay(44100.0, 512);

                // Normalisasi 0..1 -> 0..1000 ms; 0.25 = 250 ms.
                if (auto* p = proc.getAPVTS().getParameter("sampleStart"))
                    p->setValueNotifyingHost(0.25f);

                juce::AudioBuffer<float> buffer(2, 512);
                juce::MidiBuffer midi;
                midi.addEvent(juce::MidiMessage::noteOn(1, bank->slots[0].midiNote, 0.9f), 0);
                proc.processBlock(buffer, midi);

                const double pos = proc.getSamplerEngineForTest().getVoiceStartOffsetSamplesForTest(0);
                expect(pos >= 11025.0 && pos < 11025.0 + 1200.0,
                       "parameter sampleStart menggeser posisi baca lewat processBlock; pos=" + juce::String(pos));

                expect(std::abs(proc.getAPVTS().getRawParameterValue("sampleStart")->load() - 250.0f) < 1.0f,
                       "parameter sampleStart menyimpan 250 ms");

                proc.releaseResources();
            }
        }

        root.deleteRecursively();
    }

    void testMidiDemoPlayerTempoAndPadPreview()
    {
        auto bank = std::make_shared<LoadedInstrumentBank>();
        bank->instrument = InstrumentId::Lainnya;
        bank->laras = Laras::Slendro;

        auto makeVar = []()
        {
            auto v = std::make_shared<SampleVariation>();
            v->fileName = "dummy.wav";
            v->buffer.setSize(1, 64);
            return v;
        };

        SampleSlot s0; s0.midiNote = 48; s0.label = "Pad A"; s0.variations.push_back(makeVar());
        SampleSlot s1; s1.midiNote = 49; s1.label = "Pad Kosong"; // no variations
        SampleSlot s2; s2.midiNote = 50; s2.label = "Pad B"; s2.variations.push_back(makeVar());
        bank->slots = { s0, s1, s2 };

        MidiDemoPlayer midi;
        midi.prepareToPlay(44100.0);
        midi.buildPadPreviewForBank(bank, "Rebab");
        expect(midi.getSequenceName().containsIgnoreCase("Rebab"), "pad preview uses custom alat name");

        midi.setLooping(false);
        midi.setTempoBpm(110.0);
        midi.start();

        std::vector<int> triggeredNotes;
        for (int b = 0; b < 250 && midi.isPlaying(); ++b)
        {
            juce::MidiBuffer mb;
            midi.renderMidi(mb, 512);
            for (const auto meta : mb)
                if (meta.getMessage().isNoteOn())
                    triggeredNotes.push_back(meta.getMessage().getNoteNumber());
        }
        expect(triggeredNotes.size() == 2, "pad preview triggers exactly the 2 populated pads");
        if (triggeredNotes.size() == 2)
        {
            expect(triggeredNotes[0] == 48 && triggeredNotes[1] == 50,
                   "pad preview skips empty pad and preserves order");
        }

        // Tempo check: 160 BPM should trigger 2nd note in fewer blocks than 80 BPM
        auto blocksUntilSecondNote = [&](double bpm)
        {
            midi.setTempoBpm(bpm);
            midi.start();
            int seen = 0;
            for (int b = 0; b < 400; ++b)
            {
                juce::MidiBuffer mb;
                midi.renderMidi(mb, 512);
                for (const auto meta : mb)
                    if (meta.getMessage().isNoteOn() && ++seen == 2)
                        return b;
            }
            return 999;
        };
        const int slowBlocks = blocksUntilSecondNote(80.0);
        const int fastBlocks = blocksUntilSecondNote(160.0);
        expect(fastBlocks < slowBlocks, "160 BPM advances faster than 80 BPM");

        // Regression test (Important #7): switching to an empty bank must clear stale sequence
        auto emptyBank = std::make_shared<LoadedInstrumentBank>();
        emptyBank->instrument = InstrumentId::Lainnya;
        midi.buildAdaptiveDemoForBank(emptyBank, "");
        midi.start();
        juce::MidiBuffer emptyMb;
        midi.renderMidi(emptyMb, 512);
        expect(emptyMb.isEmpty(), "empty bank clears previous MIDI sequence");
        expect(midi.getSequenceName() == "Demo MIDI", "empty bank resets sequence name, got: " + midi.getSequenceName());
    }
    void testPadOrderReorderMovesContents()
    {
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("vlt_sadalaras_test_reorder_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()));
        root.createDirectory();

        SampleBankLoader loader;

        // Non-melodis: isi pad bergeser mengikuti urutan, nomor MIDI mengikuti posisi.
        {
            juce::StringArray order;
            order.add("tak"); order.add("dang"); order.add("dung");
            order.add("tong"); order.add("ket"); order.add("dlang");
            auto bank = loader.loadBank(root, InstrumentId::Kendang, Laras::Slendro, nullptr, &order);
            expect(bank != nullptr && bank->slots.size() == 6, "reorder: kendang has 6 default slots");
            expect(bank->slots[0].keyId == "tak" && bank->slots[1].keyId == "dang" && bank->slots[2].keyId == "dung",
                   "reorder: kendang contents follow moved order");
            expect(bank->slots[0].midiNote == 48 && bank->slots[1].midiNote == 49 && bank->slots[2].midiNote == 50,
                   "reorder: kendang MIDI notes follow slot position");
        }

        // Melodis (laras): urutan tampilan bergeser, nomor MIDI tetap menempel pada nada.
        {
            juce::StringArray order;
            order.add("1_2"); order.add("1_1");
            auto bank = loader.loadBank(root, InstrumentId::Slompret, Laras::Slendro, nullptr, &order);
            expect(bank != nullptr && bank->slots.size() == 15, "reorder: slompret has 15 laras slots");
            expect(bank->slots[0].keyId == "1_2" && bank->slots[1].keyId == "1_1", "reorder: laras contents follow order");
            expect(bank->slots[0].midiNote == 50 && bank->slots[1].midiNote == 48, "reorder: laras MIDI notes stay attached to note");
            expect(bank->midiToSlotIndex.count(50) == 1 && bank->midiToSlotIndex[50] == 0,
                   "reorder: laras midiToSlotIndex follows moved slot");
        }

        root.deleteRecursively();
    }

    // Pad/variasi dari folder Samples bisa dihapus dari dalam app: berkas di-hidden
    // (tetap utuh di disk), bank dimuat ulang tanpa berkas itu, Ctrl+Z mengembalikan.
    void testDeleteSamplePadAndVariation()
    {
        juce::ScopedJuceInitialiser_GUI juceInit;
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("vlt_test_delsample_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()));
        auto samplesDir = root.getChildFile("Samples").getChildFile("common").getChildFile("kendang");
        expect(writeTestAudioFile(samplesDir.getChildFile("tak").getChildFile("tak_disk.wav"), false, 44100.0, 0.5),
               "delsample: write tak wav in Samples folder");
        expect(writeTestAudioFile(samplesDir.getChildFile("dung").getChildFile("dung_dasar.wav"), false, 44100.0, 0.5),
               "delsample: write dung wav in Samples folder");

        {
            VLTSadalarasAudioProcessor proc;
            proc.setLibraryRoot(root);
            proc.reloadActiveBank();

            auto bank = proc.getActiveBankSnapshot();
            expect(bank != nullptr && bank->slots.size() >= 2, "delsample: bank loaded with 2 sample pads");
            if (bank == nullptr || bank->slots.size() < 2)
                return;

            const int takIdx = [&]
            {
                for (int i = 0; i < static_cast<int>(bank->slots.size()); ++i)
                    if (bank->slots[static_cast<size_t>(i)].keyId == "tak")
                        return i;
                return -1;
            }();
            expect(takIdx >= 0, "delsample: tak slot found");
            if (takIdx < 0)
                return;

            // 1. Hapus pad tak (sumbernya folder Samples).
            auto err = proc.deleteSlot(takIdx);
            expect(err.isEmpty(), "delsample: deleteSlot on Samples pad succeeds; err=" + err);

            bank = proc.getActiveBankSnapshot();
            bool takStillThere = false;
            int takVariations = 0;
            for (const auto& s : bank->slots)
                if (s.keyId == "tak")
                {
                    takStillThere = true;
                    takVariations = static_cast<int>(s.variations.size());
                }
            expect(!takStillThere || takVariations == 0, "delsample: tak pad empty after delete");

            // 2. Hapus variasi folder Samples pada pad dung.
            int dungIdx = -1, dungVars = 0;
            for (int i = 0; i < static_cast<int>(bank->slots.size()); ++i)
                if (bank->slots[static_cast<size_t>(i)].keyId == "dung")
                {
                    dungIdx = i;
                    dungVars = static_cast<int>(bank->slots[static_cast<size_t>(i)].variations.size());
                }
            expect(dungIdx >= 0 && dungVars == 1, "delsample: dung pad has 1 variation");
            if (dungIdx >= 0 && dungVars == 1)
            {
                auto err2 = proc.removeVariationFromSlot(dungIdx, 0);
                expect(err2.isEmpty(), "delsample: removeVariationFromSlot on Samples variation succeeds; err=" + err2);
                bank = proc.getActiveBankSnapshot();
                int dungVarsAfter = 0;
                for (const auto& s : bank->slots)
                    if (s.keyId == "dung")
                        dungVarsAfter = static_cast<int>(s.variations.size());
                expect(dungVarsAfter == 0, "delsample: dung variation removed after hide+reload");
            }

            // 3. Ctrl+Z mengembalikan berkas yang disembunyikan.
            expect(proc.canUndoPadEdit(), "delsample: undo available");
            proc.undoPadEdit();
            bank = proc.getActiveBankSnapshot();
            int dungRestored = 0, takRestored = 0;
            for (const auto& s : bank->slots)
            {
                if (s.keyId == "dung") dungRestored = static_cast<int>(s.variations.size());
                if (s.keyId == "tak") takRestored = static_cast<int>(s.variations.size());
            }
            expect(dungRestored == 1, "delsample: undo restores dung variation");
            expect(takRestored == 1, "delsample: undo restores tak pad");
        }

        root.deleteRecursively();
    }
    std::shared_ptr<LoadedInstrumentBank> makeSimpleTwoPadBank()
    {
        auto bank = std::make_shared<LoadedInstrumentBank>();
        bank->instrument = InstrumentId::Lainnya;
        bank->laras = Laras::Slendro;
        auto v = std::make_shared<SampleVariation>();
        v->fileName = "dummy.wav";
        v->buffer.setSize(1, 64);
        SampleSlot s0; s0.midiNote = 48; s0.label = "A"; s0.variations.push_back(v);
        SampleSlot s1; s1.midiNote = 50; s1.label = "B"; s1.variations.push_back(v);
        bank->slots = { s0, s1 };
        return bank;
    }

    // Mensimulasikan host DAW: ppq maju tiap blok. Mengembalikan jarak sampel antar note-on pertama & kedua.
    int hostClockSampleGap(double hostBpm, double startPpq, bool hostPlaying, int& firstNoteOut, int& firstOffsetOut)
    {
        auto bank = makeSimpleTwoPadBank();
        MidiDemoPlayer p;
        p.prepareToPlay(44100.0);
        p.setLooping(true);
        p.setFollowHostTransport(true);
        p.buildAdaptiveDemoForBank(bank, "");

        double ppq = startPpq;
        const double blockBeats = (64.0 / 44100.0) * (hostBpm / 60.0);
        p.setHostTempo(hostBpm, ppq, hostPlaying, 4);
        p.start();

        int counter = 0, firstPos = -1, secondPos = -1;
        int firstNote = -1, firstOffset = -1;
        for (int b = 0; b < 20000 && secondPos < 0; ++b)
        {
            p.setHostTempo(hostBpm, ppq, hostPlaying, 4);
            juce::MidiBuffer mb;
            p.renderMidi(mb, 64);
            for (const auto md : mb)
            {
                if (!md.getMessage().isNoteOn())
                    continue;
                if (firstPos < 0)
                {
                    firstPos = counter + md.samplePosition;
                    firstNote = md.getMessage().getNoteNumber();
                    firstOffset = md.samplePosition;
                }
                else
                {
                    secondPos = counter + md.samplePosition;
                    break;
                }
            }
            counter += 64;
            ppq += blockBeats;
        }
        firstNoteOut = firstNote;
        firstOffsetOut = firstOffset;
        return (firstPos >= 0 && secondPos >= 0) ? (secondPos - firstPos) : -1;
    }

    void testMidiDemoFollowsHostTempo()
    {
        int n1 = -1, n2 = -1, o1 = -1, o2 = -1;
        // Di 60 BPM jarak dua langkah (0,5 beat) = 0,5 dtk = 22050 sampel; di 120 BPM = 11025 sampel.
        const int gap60 = hostClockSampleGap(60.0, 0.0, true, n1, o1);
        const int gap120 = hostClockSampleGap(120.0, 0.0, true, n2, o2);
        expect(gap60 > 0 && gap120 > 0, "host tempo: events emitted at both tempos");
        if (gap60 > 0 && gap120 > 0)
        {
            expect(std::abs(gap60 - 22050) <= 128, "host 60 BPM gap ~0.5s, got " + juce::String(gap60));
            expect(std::abs(gap120 - 11025) <= 128, "host 120 BPM gap ~0.25s, got " + juce::String(gap120));
            expect(gap60 > gap120 * 3 / 2, "halving BPM roughly doubles the gap");
        }

        // Transport DAW berhenti -> tidak ada event (gate).
        {
            auto bank = makeSimpleTwoPadBank();
            MidiDemoPlayer p;
            p.prepareToPlay(44100.0);
            p.setFollowHostTransport(true);
            p.buildAdaptiveDemoForBank(bank, "");
            p.setHostTempo(120.0, 0.0, false, 4);
            p.start();
            juce::MidiBuffer mb;
            p.renderMidi(mb, 512);
            expect(mb.isEmpty(), "host transport stopped gates the demo");
            expect(p.isWaitingForHostTransport(), "demo reports waiting for host transport");
        }

        // Phase-lock: ppq 3.999 (1 ms sebelum beat 4) -> note-on jatuh ~22 sampel di blok 512.
        {
            auto bank = makeSimpleTwoPadBank();
            MidiDemoPlayer p;
            p.prepareToPlay(44100.0);
            p.setFollowHostTransport(true);
            p.buildAdaptiveDemoForBank(bank, "");
            p.setHostTempo(120.0, 3.999, true, 4);
            p.start();
            juce::MidiBuffer mb;
            p.renderMidi(mb, 512);
            int firstOffset = -1;
            for (const auto md : mb)
                if (md.getMessage().isNoteOn()) { firstOffset = md.samplePosition; break; }
            expect(firstOffset >= 10 && firstOffset <= 40,
                   "phase-lock: note-on lands on beat 4 grid, offset=" + juce::String(firstOffset));
        }

        // Mode manual: sinkron dimatikan -> pakai tempo internal, bukan BPM host.
        {
            auto bank = makeSimpleTwoPadBank();
            MidiDemoPlayer p;
            p.prepareToPlay(44100.0);
            p.setFollowHostTransport(false);
            p.setTempoBpm(60.0);
            p.buildAdaptiveDemoForBank(bank, "");
            p.setHostTempo(240.0, 0.0, true, 4);
            p.start();
            int counter = 0, firstPos = -1, secondPos = -1;
            for (int b = 0; b < 20000 && secondPos < 0; ++b)
            {
                juce::MidiBuffer mb;
                p.renderMidi(mb, 64);
                for (const auto md : mb)
                    if (md.getMessage().isNoteOn())
                    {
                        if (firstPos < 0) firstPos = counter + md.samplePosition;
                        else { secondPos = counter + md.samplePosition; break; }
                    }
                counter += 64;
            }
            const int gap = (firstPos >= 0 && secondPos >= 0) ? (secondPos - firstPos) : -1;
            expect(gap > 0 && std::abs(gap - 22050) <= 128,
                   "manual tempo ignores host BPM, gap=" + juce::String(gap));
        }
    }

    void testPiano88Geometry()
    {
        using namespace PianoKeyboardGeometry;
        expect(PianoKeyboardGeometry::defaultLayoutSetting({}) == "piano88", "layout: empty defaults piano88");
        expect(PianoKeyboardGeometry::defaultLayoutSetting("pad") == "pad", "layout: saved pad remains pad");
        expect(PianoKeyboardGeometry::defaultLayoutSetting("tuts") == "tuts", "layout: saved tuts remains supported");
        expect(PianoKeyboardGeometry::clampPianoOctaveShift(-1) == 0, "piano range: lower shift clamps");
        expect(PianoKeyboardGeometry::clampPianoOctaveShift(99) == 7, "piano range: upper shift clamps");
        expect(PianoKeyboardGeometry::clampPianoRangeStart(0) == 21, "piano range: start clamps to A0");
        expect(PianoKeyboardGeometry::clampPianoRangeStart(100) == 73, "piano range: end clamps to C8");

        int whiteCount = 0, blackCount = 0;
        for (int n = kLowestNote; n <= kHighestNote; ++n)
        {
            if (isBlackKey(n)) ++blackCount;
            else if (isWhiteKey(n)) ++whiteCount;
        }
        expect(kLowestNote == 21 && kHighestNote == 108, "piano88: range A0-C8 = MIDI 21-108");
        expect(whiteCount == 52, "piano88: 52 white keys");
        expect(blackCount == 36, "piano88: 36 black keys");
        expect(whiteCount + blackCount == 88, "piano88: total 88 keys");

        expect(whiteIndexForMidi(21) == 0, "piano88: A0 is white index 0");
        expect(midiForWhiteIndex(0) == 21, "piano88: white index 0 is A0");
        expect(whiteIndexForMidi(108) == 51, "piano88: C8 is white index 51");
        expect(midiForWhiteIndex(51) == 108, "piano88: white index 51 is C8");
        expect(whiteIndexForMidi(22) == -1, "piano88: black key has no white index");
        expect(isBlackKey(22) && isWhiteKey(23) && isWhiteKey(24), "piano88: A#0 black, B0/C1 white");
        expect(!isBlackKey(21) && !isBlackKey(108), "piano88: A0 and C8 are white");
        expect(!isValidNote(20) && !isValidNote(109), "piano88: out of range rejected");

        // Geometri area 520 x 200 -> 10 px per tuts putih.
        const juce::Rectangle<float> area(0.0f, 0.0f, 520.0f, 200.0f);
        const auto c3 = pianoKeyRect(area, 48);
        const auto a0 = pianoKeyRect(area, 21);
        expect(std::abs(c3.getWidth() - 10.0f) < 0.01f, "piano88: white key width = area/52");
        expect(std::abs(a0.getX() - 0.0f) < 0.01f, "piano88: A0 starts at left edge");
        expect(pianoKeyRect(area, 20).isEmpty() && pianoKeyRect(area, 109).isEmpty(),
               "piano88: rect empty outside range");

        // Tuts hitam diprioritaskan saat klik.
        const auto aSharp0 = pianoKeyRect(area, 22);
        expect(!aSharp0.isEmpty() && aSharp0.getWidth() < c3.getWidth(), "piano88: black key narrower than white");
        expect(midiNoteAtPoint(area, aSharp0.getCentre()) == 22, "piano88: click on black key hits black note");
        expect(midiNoteAtPoint(area, { 5.0f, 150.0f }) == 21, "piano88: click below black key hits white A0");
        expect(midiNoteAtPoint(area, { 10.0f, 150.0f }) == 23, "piano88: click on white B0");
        expect(midiNoteAtPoint(area, { -1.0f, 10.0f }) == -1, "piano88: click outside area = none");
        expect(PianoKeyboardGeometry::midiNoteAtPoint(area, { 519.9f, 199.0f }) == 108, "piano88: bottom-right is C8");
        const juce::Rectangle<float> shiftedArea(0.0f, 0.0f, 520.0f, 200.0f);
        const auto d5 = PianoKeyboardGeometry::pianoRangeKeyRect(shiftedArea, 73, 74);
        expect(PianoKeyboardGeometry::pianoRangeMidiNoteAtPoint(shiftedArea, 73, d5.getCentre()) == 74,
               "piano range: white-key hit test follows visible start");
    }

    void testTempoTagDetectionInFileNames()
    {
        expect(std::abs(SampleBankLoader::detectTempoBpmFromFileName("kendang_120bpm") - 120.0) < 0.001,
               "tempo tag: kendang_120bpm = 120");
        expect(std::abs(SampleBankLoader::detectTempoBpmFromFileName("rebab_90 BPM_v2") - 90.0) < 0.001,
               "tempo tag: rebab_90 BPM_v2 = 90");
        expect(std::abs(SampleBankLoader::detectTempoBpmFromFileName("dung_75bpm_v1") - 75.0) < 0.001,
               "tempo tag: dung_75bpm_v1 = 75");
        expect(std::abs(SampleBankLoader::detectTempoBpmFromFileName("gong-100.5bpm") - 100.5) < 0.001,
               "tempo tag: decimal BPM allowed");
        expect(SampleBankLoader::detectTempoBpmFromFileName("dung_tak_v1") == 0.0,
               "tempo tag: no tag = 0");
        expect(SampleBankLoader::detectTempoBpmFromFileName("x_999bpm") == 0.0,
               "tempo tag: out of range rejected");
        expect(SampleBankLoader::detectTempoBpmFromFileName("x_10bpm") == 0.0,
               "tempo tag: below 20 rejected");
    }

    double estimateFrequencyZeroCrossings(const juce::AudioBuffer<float>& buf, int start, int end)
    {
        const int n = buf.getNumSamples();
        start = juce::jmax(1, start);
        end = juce::jmin(n, end);
        int crossings = 0;
        float prev = buf.getSample(0, start - 1);
        for (int i = start; i < end; ++i)
        {
            const float cur = buf.getSample(0, i);
            if ((prev <= 0.0f && cur > 0.0f) || (prev >= 0.0f && cur < 0.0f))
                ++crossings;
            prev = cur;
        }
        return 0.5 * static_cast<double>(crossings) * 44100.0 / static_cast<double>(juce::jmax(1, end - start));
    }

    void testWsolaStretchPreservesPitch()
    {
        const int len = 44100;
        juce::AudioBuffer<float> sine(1, len);
        for (int i = 0; i < len; ++i)
            sine.setSample(0, i, 0.6f * std::sin(2.0 * juce::MathConstants<double>::pi * 440.0 * i / 44100.0));

        auto fast = SadalarasTimeStretch::stretchBuffer(sine, 1.5);
        expect(fast.getNumSamples() > 0 && std::abs(fast.getNumSamples() - 29400) < 2500,
               "wsola: 1.5x stretch length ~ 29400, got " + juce::String(fast.getNumSamples()));
        const double fFast = estimateFrequencyZeroCrossings(fast, 4000, fast.getNumSamples() - 4000);
        expect(std::abs(fFast - 440.0) < 12.0, "wsola: pitch preserved at 1.5x, got " + juce::String(fFast, 1));

        auto slow = SadalarasTimeStretch::stretchBuffer(sine, 0.75);
        expect(slow.getNumSamples() > 0 && std::abs(slow.getNumSamples() - 58800) < 4000,
               "wsola: 0.75x stretch length ~ 58800, got " + juce::String(slow.getNumSamples()));
        const double fSlow = estimateFrequencyZeroCrossings(slow, 4000, slow.getNumSamples() - 4000);
        expect(std::abs(fSlow - 440.0) < 12.0, "wsola: pitch preserved at 0.75x, got " + juce::String(fSlow, 1));
    }

    int renderVoiceUntilDone(SadalarasSamplerEngine& engine, juce::AudioBuffer<float>* capture = nullptr)
    {
        int rendered = 0;
        for (int b = 0; b < 4000; ++b)
        {
            juce::MidiBuffer mb;
            if (b == 0)
                mb.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
            juce::AudioBuffer<float> buf(1, 256);
            buf.clear();
            engine.renderBlock(buf, mb);
            if (capture != nullptr)
            {
                const int old = capture->getNumSamples();
                capture->setSize(1, old + 256, true, true, false);
                capture->copyFrom(0, old, buf, 0, 0, 256);
            }
            rendered += 256;
            if (b > 2 && engine.getActiveVoiceCount() == 0)
                break;
        }
        return rendered;
    }

    void testSamplerEngineFollowsTempo()
    {
        auto makeBank = [](double sourceBpm, TempoStretchMode mode, bool sineWave)
        {
            auto bank = std::make_shared<LoadedInstrumentBank>();
            bank->instrument = InstrumentId::Kendang;
            SampleSlot slot;
            slot.midiNote = 48;
            slot.keyId = "dung";
            slot.label = "Dung";
            slot.playbackMode = PlaybackMode::OneShot;
            slot.modeOverridden = true;
            slot.sourceBpm = sourceBpm;
            slot.sourceBpmOverridden = true;
            slot.stretchMode = mode;
            slot.stretchModeOverridden = true;
            auto var = std::make_shared<SampleVariation>();
            var->fileName = "test.wav";
            var->sampleRate = 44100.0;
            var->buffer.setSize(1, 44100);
            if (sineWave)
            {
                for (int i = 0; i < 44100; ++i)
                    var->buffer.setSample(0, i, 0.5f * std::sin(2.0 * juce::MathConstants<double>::pi * 440.0 * i / 44100.0));
            }
            else
            {
                var->buffer.clear();
                var->buffer.setSample(0, 22050, 1.0f);
            }
            slot.variations.push_back(var);
            bank->slots.push_back(slot);
            bank->midiToSlotIndex[48] = 0;
            return bank;
        };

        auto prepareEngine = [](SadalarasSamplerEngine& e, double bpm, const std::shared_ptr<LoadedInstrumentBank>& bank)
        {
            e.prepareToPlay(44100.0);
            e.setBank(bank);
            e.setGlobalPlaybackDefaults(0.0f, true);
            e.updateParameters(0.001f, 0.001f, 1.0f, 0.01f, VariationMode::RoundRobin, false, false, 0.0f, 0.0f, 1);
            e.setTempoBpm(bpm);
        };

        // Varispeed: BPM 2x dari BPM asli -> durasi separuh, nada ikut bergeser.
        int durV100 = 0, durV200 = 0;
        {
            SadalarasSamplerEngine e;
            prepareEngine(e, 100.0, makeBank(100.0, TempoStretchMode::Varispeed, true));
            durV100 = renderVoiceUntilDone(e);
        }
        {
            SadalarasSamplerEngine e;
            prepareEngine(e, 200.0, makeBank(100.0, TempoStretchMode::Varispeed, true));
            durV200 = renderVoiceUntilDone(e);
        }
        expect(durV100 > 150 && durV200 > 50, "varispeed: voice rendered at both tempos");
        expect(std::abs(static_cast<double>(durV100) / juce::jmax(1, durV200) - 2.0) < 0.25,
               "varispeed: 2x BPM halves duration, ratio=" + juce::String(static_cast<double>(durV100) / juce::jmax(1, durV200), 2));

        // Tanpa BPM asli (0) -> tidak ikut tempo (rasio 1.0).
        int durNoTag = 0;
        {
            SadalarasSamplerEngine e;
            prepareEngine(e, 200.0, makeBank(0.0, TempoStretchMode::Varispeed, true));
            durNoTag = renderVoiceUntilDone(e);
        }
        expect(std::abs(durNoTag - durV100) < 512, "no source BPM: duration unaffected by host tempo");

        // Jaga Nada (WSOLA): durasi mengikuti tempo (lebih pendek), frekuensi tetap ~440 Hz.
        int durW200 = 0;
        double freqW200 = 0.0;
        {
            SadalarasSamplerEngine e;
            prepareEngine(e, 200.0, makeBank(100.0, TempoStretchMode::JagaNada, true));
            juce::AudioBuffer<float> captured(1, 0);
            durW200 = renderVoiceUntilDone(e, &captured);
            freqW200 = captured.getNumSamples() > 8000
                           ? estimateFrequencyZeroCrossings(captured, 4000, captured.getNumSamples() - 2000)
                           : 0.0;
        }
        expect(durW200 > 50, "jaga nada: voice rendered");
        expect(durW200 < durV100 * 0.70, "jaga nada: 2x BPM shortens duration, got " + juce::String(durW200)
                                            + " vs natural " + juce::String(durV100));
        expect(std::abs(freqW200 - 440.0) < 15.0,
               "jaga nada: pitch stays ~440 Hz at 2x tempo, got " + juce::String(freqW200, 1));
    }

    void testMidiExportWithTempoMap()
    {
        auto bank = makeSimpleTwoPadBank();
        MidiDemoPlayer p;
        p.prepareToPlay(44100.0);
        p.setLooping(true);
        p.setFollowHostTransport(true);
        p.setHostTempo(120.0, 0.0, true, 4);
        p.buildAdaptiveDemoForBank(bank, "");

        const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory)
                           .getChildFile("vlt_midi_export_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()) + ".mid");
        expect(p.saveMidiFileWithTempo(f, 128.0), "midi export: write file with tempo map");
        expect(f.existsAsFile() && f.getSize() > 20, "midi export: file exists and non-empty");

        juce::FileInputStream in(f);
        juce::MidiFile mf;
        expect(mf.readFrom(in), "midi export: file readable as MIDI");
        bool foundTempo = false;
        int noteOns = 0;
        for (int t = 0; t < mf.getNumTracks(); ++t)
        {
            if (const auto* track = mf.getTrack(t))
            {
                for (int i = 0; i < track->getNumEvents(); ++i)
                {
                    const auto& m = track->getEventPointer(i)->message;
                    if (m.isTempoMetaEvent()
                        && std::abs(m.getTempoSecondsPerQuarterNote() - 60.0 / 128.0) < 0.005)
                        foundTempo = true;
                    if (m.isNoteOn())
                        ++noteOns;
                }
            }
        }
        expect(foundTempo, "midi export: tempo map matches 128 BPM");
        expect(noteOns > 0, "midi export: sequence notes present");
        f.deleteFile();
    }

    void testAudioDemoPlayerTempoRatioDuration()
    {
        juce::TimeSliceThread readThread("TestDemoReaderTempo");
        readThread.startThread();
        AudioDemoPlayer player(readThread);
        player.prepareToPlay(44100.0, 512);

        const auto tmp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("vlt_demo_tempo_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()) + ".wav");
        expect(writeTestAudioFile(tmp, false, 44100.0, 0.5), "write tempo test wav");
        juce::String err;
        expect(player.loadAudioFile(tmp, err), "load test wav for tempo ratio");
        const double natural = player.getDurationSeconds();
        player.setTempoRatio(2.0);
        const double faster = player.getDurationSeconds();
        expect(natural > 0.45 && std::abs(faster - natural / 2.0) < 0.01,
               "demo player: 2x tempo ratio halves playback duration");
        player.setTempoRatio(1.0);
        tmp.deleteFile();
    }

    // --- Paket alat .vltalat v2: manifest, validasi, dan polyphony 32 ---

    void testAlatPackageSpecManifest()
    {
        AlatPackageSpec spec;
        spec.name = "Rebab";
        spec.category = "Alat Tambahan";
        spec.laras = "Non-Laras";
        spec.recorder = "Budi Santoso";
        spec.notes = "Rekaman 2026, mic dinamis";
        spec.padNames.add("Dung");
        spec.padNames.add("Tak");

        auto xml = std::make_unique<juce::XmlElement>("VltAlatPackage");
        spec.writeToXml(*xml);

        // Tulis ke memory, baca kembali, bandingkan.
        juce::MemoryOutputStream mos;
        xml->writeTo(mos);
        auto root = juce::XmlDocument::parse(mos.toString());
        expect(root != nullptr, "manifest.xml: root element ada");

        AlatPackageSpec read;
        juce::String err;
        expect(root != nullptr && AlatPackageSpec::readFromXml(*root, read, err), "manifest.xml: readFromXml sukses");
        expect(read.name == "Rebab", "manifest.xml: name dipertahankan");
        expect(read.category == "Alat Tambahan", "manifest.xml: category dipertahankan");
        expect(read.laras == "Non-Laras", "manifest.xml: laras dipertahankan");
        expect(read.recorder == "Budi Santoso", "manifest.xml: recorder dipertahankan");
        expect(read.padNames.size() == 2, "manifest.xml: 2 pad dipertahankan");
        expect(read.padNames[0] == "Dung" && read.padNames[1] == "Tak", "manifest.xml: nama pad dipertahankan");

        // Versi di luar rentang ditolak.
        auto badXml = std::make_unique<juce::XmlElement>("VltAlatPackage");
        badXml->setAttribute("version", 99);
        badXml->setAttribute("name", "X");
        juce::String err2;
        expect(!AlatPackageSpec::readFromXml(*badXml, read, err2), "manifest.xml: version 99 ditolak");
        expect(err2.isNotEmpty(), "manifest.xml: version di luar rentang memberi pesan error");

        // Tanpa nama ditolak.
        auto noName = std::make_unique<juce::XmlElement>("VltAlatPackage");
        noName->setAttribute("version", 2);
        juce::String err3;
        expect(!AlatPackageSpec::readFromXml(*noName, read, err3), "manifest.xml: tanpa name ditolak");
    }

    void testAlatPackageRoundTrip()
    {
        auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                        .getChildFile("vltTestAlat_" + juce::String(juce::Random::getSystemRandom().nextInt(1000000)));
        auto samplesDir = root.getChildFile("Samples").getChildFile("common")
                              .getChildFile("kendang").getChildFile("test");
        expect(writeTestAudioFile(samplesDir.getChildFile("test_tone.wav"), false, 44100.0, 2.0),
               "write test wav for alat package round trip");

        const juce::String alatName = "TestRebab_" + juce::String(juce::Random::getSystemRandom().nextInt(1000000000));
        {
            VLTSadalarasAudioProcessor proc;
            proc.setLibraryRoot(root);
            proc.reloadActiveBank();

            // Tambah alat "Rebab" dengan 3 pad.
            juce::StringArray pads { "Dung", "Tak", "Pangsek" };
            auto err = proc.addAlat(alatName, pads, {});
            expect(err.isEmpty(), "addAlat test instrument sukses: " + err);
            expect(proc.getLainnyaAlat() == alatName, "addAlat: nama instrumen test tersimpan");

            // Ekspor paket.
            auto packageFile = root.getChildFile(alatName + ".vltalat");
            auto exportErr = proc.exportAlatPackage(packageFile);
            expect(exportErr.isEmpty() || exportErr.contains("tidak ditemukan"),
                   "exportAlatPackage sukses atau hanya peringatan rekaman hilang: " + exportErr);
            expect(packageFile.existsAsFile(), "paket .vltalat tertulis ke disk");

            // Verifikasi isi zip: manifest.xml + alat.csv harus ada.
            juce::ZipFile zip(packageFile);
            expect(zip.getNumEntries() >= 2, "paket punya minimal 2 entri (manifest + csv)");
            expect(zip.getIndexOfFileName("manifest.xml") >= 0, "paket berisi manifest.xml");
            expect(zip.getIndexOfFileName("alat.csv") >= 0, "paket berisi alat.csv");

            // Impor ke processor baru.
            VLTSadalarasAudioProcessor proc2;
            proc2.setLibraryRoot(root);
            auto importErr = proc2.importAlatPackage(packageFile);
            expect(importErr.isEmpty(), "importAlatPackage sukses: " + importErr);
            expect(proc2.getLainnyaAlat().startsWith(alatName),
                   "importAlatPackage: nama alat dipertahankan atau diberi suffix duplikat; actual=" + proc2.getLainnyaAlat());
        }

        // Bersihkan berkas impor yang menulis ke folder alat pengguna.
        juce::String safeName = alatName.toLowerCase();
        VLTSadalarasAudioProcessor::getUserAlatDirectory()
            .getChildFile("paket").getChildFile(safeName).deleteRecursively();
        root.deleteRecursively();
    }

    void testPolyphonyUpTo32Voices()
    {
        // Verifikasi kMaxVoices sudah 32 (bukan 16).
        expect(SadalarasSamplerEngine::kMaxVoices == 32,
               "kMaxVoices = 32 (polyphony naik dari 16); actual = " + juce::String(SadalarasSamplerEngine::kMaxVoices));

        // Bangun engine dengan bank berisi beberapa slot, trigger > 16 nada sekaligus,
        // pastikan tidak ada voice yang hilang.
        auto bank = std::make_shared<LoadedInstrumentBank>();
        bank->instrument = InstrumentId::Lainnya;
        bank->laras = Laras::Slendro;

        auto makeVar = []()
        {
            auto v = std::make_shared<SampleVariation>();
            v->fileName = "dummy.wav";
            v->buffer.setSize(1, 44100 * 10);
            v->buffer.clear();
            return v;
        };

        // 5 slot x 2 variasi = 10 variasi, cukup untuk trigger 20+ nada.
        for (int i = 0; i < 5; ++i)
        {
            SampleSlot s;
            s.midiNote = 48 + i;
            s.label = "Pad " + juce::String(i + 1);
            s.variations.push_back(makeVar());
            s.variations.push_back(makeVar());
            bank->midiToSlotIndex[s.midiNote] = bank->slots.size();
            bank->slots.push_back(std::move(s));
        }

        SadalarasSamplerEngine engine;
        engine.prepareToPlay(44100.0);
        engine.setBank(std::move(bank));
        engine.updateParameters(0.01f, 0.5f, 0.8f, 1.0f,
                                VariationMode::RoundRobin, false, true,
                                0.0f, 0.0f, 1);

        // Trigger 24 nada (lebih dari 16) tanpa note-off — voice stealing harus aktif.
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        for (int i = 0; i < 24; ++i)
            midi.addEvent(juce::MidiMessage::noteOn(1, 48 + (i % 5), 0.9f), 0);
        engine.renderBlock(buf, midi);

        expect(engine.getActiveVoiceCount() == 24,
               "active voice count = 24 setelah 24 note-on; actual = " + juce::String(engine.getActiveVoiceCount()));
        expect(engine.getTriggerCount() == 24,
               "trigger count = 24; actual = " + juce::String(engine.getTriggerCount()));
    }
}

void testSessionMergeIntoAndPianoHitTest()
{
    using namespace PianoKeyboardGeometry;

    // mergeInto: baris kosong dilewati, nomor baris dihitung ulang, sesi aktif tidak hilang.
    {
        SamplingSession target;
        SamplingSessionRow base;
        base.no = "1";
        base.instrumen = "KENDANG";
        base.teknikArtikulasi = "Dung";
        target.rows.push_back(base);

        SamplingSession incoming;
        SamplingSessionRow a; a.instrumen = "GONG"; a.teknikArtikulasi = "Gong Ageng";
        SamplingSessionRow b; b.instrumen = "GONG"; b.keterangan = "deskripsi tanpa teknik";
        SamplingSessionRow c; // baris kosong -> dilewati
        incoming.rows = { a, b, c };

        const auto summary = SessionTemplateIO::mergeInto(target, incoming);
        expect(target.rows.size() == 3, "merge: 1 existing + 2 incoming rows");
        expect(target.rows[1].instrumen == "GONG" && target.rows[1].teknikArtikulasi == "Gong Ageng",
               "merge: incoming row appended");
        expect(target.rows[1].no == "2" && target.rows[2].no == "3", "merge: row numbers renumbered");
        expect(summary.contains("2 baris ditambahkan") && summary.contains("1 baris dilewati"),
               "merge: summary counts added and skipped");
    }

    // Hit-test piano mengikuti area gambar (22 px legenda di bawah).
    {
        const juce::Rectangle<float> area(0.0f, 0.0f, 520.0f, 200.0f);
        const auto trimmed = area.withTrimmedBottom(22.0f);
        expect(trimmed.getHeight() == 178.0f, "piano hit-test: legend strip 22px excluded");
        // Titik di 10px teratas tuts putih pertama (A0) -> nada 21.
        expect(pianoRangeMidiNoteAtPoint(trimmed, 21, { 5.0f, 8.0f }) == 21,
               "piano hit-test: first white key at top of trimmed area");
        // Titik di strip legenda (di luar area terpangkas) tidak mengenai tuts apa pun.
        expect(pianoRangeMidiNoteAtPoint(trimmed, 21, { 5.0f, 190.0f }) == -1,
               "piano hit-test: legend strip returns no note");
    }

    // Kunci midi_<n> menempel pada nadanya di bank non-laras (input tuts piano 88).
    {
        expect(SampleBankLoader::midiNoteFromCustomKeyId("midi_60") == 60,
               "custom key: midi_60 parses to note 60");
        expect(SampleBankLoader::midiNoteFromCustomKeyId("dung") == -1,
               "custom key: plain technique is not a custom note");
        expect(SampleBankLoader::midiNoteFromCustomKeyId("midi_999") == -1,
               "custom key: out-of-range note rejected");
        expect(SampleBankLoader::customMidiKeyId(21) == "midi_21",
               "custom key: note 21 formats as midi_21");

        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("vlt_sadalaras_test_midinote_" + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()));
        root.createDirectory();
        auto wav = root.getChildFile("Samples/common/kendang/midi_60.wav");
        auto wavTak = root.getChildFile("Samples/common/kendang/tak/tak_disk.wav");
        juce::WavAudioFormat wavFormat;
        auto writeSilentWav = [&wavFormat](const juce::File& f)
        {
            f.getParentDirectory().createDirectory();
            std::unique_ptr<juce::AudioFormatWriter> w(wavFormat.createWriterFor(
                new juce::FileOutputStream(f), 44100.0, 1, 16, {}, 0));
            if (w == nullptr)
                return false;
            juce::AudioBuffer<float> buf(1, 4410); buf.clear();
            w->writeFromAudioSampleBuffer(buf, 0, buf.getNumSamples());
            return true;
        };
        if (writeSilentWav(wav) && writeSilentWav(wavTak))
        {
            juce::StringArray order;
            order.add("midi_60"); order.add("tak");
            SampleBankLoader loader;
            auto bank = loader.loadBank(root, InstrumentId::Kendang, Laras::Slendro, nullptr, &order);
            expect(bank != nullptr && bank->slots.size() == 2, "custom key: 2 slots loaded");
            if (bank != nullptr && bank->slots.size() == 2)
            {
                expect(bank->slots[0].keyId == "midi_60" && bank->slots[0].midiNote == 60,
                       "custom key: midi_60 slot keeps note 60 after reorder");
                expect(bank->slots[1].keyId == "tak" && bank->slots[1].midiNote == 49,
                       "custom key: plain pad follows position (48 + index)");
                expect(bank->midiToSlotIndex.count(60) == 1 && bank->midiToSlotIndex[60] == 0,
                       "custom key: midiToSlotIndex maps 60 to slot 0");
            }
        }
        root.deleteRecursively();
    }
}

int main()
{
    testSampleBankMultiFormatAndSourceTracking();
    testNormalizeProfessionalLanguagePreservesArchiveAndFixesTypos();
    testAudioDemoPlayerStreamsAndHandlesMissingFile();
    testSampleStartAndPlaybackModes();
    testSampleStartGlobalPathMovesReadPosition();
    testProcessorSampleStartChain();
    testGlobalPlaybackModeOneShotAndKlasik();
    testTutsColourRuleAndTuningReference();
    testMidiDemoPlayerTempoAndPadPreview();
    testPadOrderReorderMovesContents();
    testDeleteSamplePadAndVariation();
    testMidiDemoFollowsHostTempo();
    testPiano88Geometry();
    testTempoTagDetectionInFileNames();
    testWsolaStretchPreservesPitch();
    testSamplerEngineFollowsTempo();
    testMidiExportWithTempoMap();
    testAudioDemoPlayerTempoRatioDuration();
    testAlatPackageSpecManifest();
    testAlatPackageRoundTrip();
    testPolyphonyUpTo32Voices();
    testSessionMergeIntoAndPianoHitTest();
    if (gFailures == 0)
    {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << gFailures << " TEST(S) FAILED\n";
    return 1;
}
