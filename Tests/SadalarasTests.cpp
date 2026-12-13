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
}

int main()
{
    testSampleBankMultiFormatAndSourceTracking();
    if (gFailures == 0)
    {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cerr << gFailures << " TEST(S) FAILED\n";
    return 1;
}
