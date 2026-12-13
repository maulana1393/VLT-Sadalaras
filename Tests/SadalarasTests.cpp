#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include "SampleBank.h"
#include "SessionTemplate.h"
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
    }
}

int main()
{
    testSampleBankMultiFormatAndSourceTracking();
    testNormalizeProfessionalLanguagePreservesArchiveAndFixesTypos();
    if (gFailures == 0)
    {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << gFailures << " TEST(S) FAILED\n";
    return 1;
}
