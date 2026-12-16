#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <atomic>
#include <cmath>
#include <memory>

// Pemutar audio streaming dari disk berbasis ring buffer lock-free (AbstractFifo).
// Thread latar belakang (TimeSliceThread) membaca & melakukan resampling; audio thread
// (renderMixInto) murni lock-free dan wait-free tanpa alokasi memori.
class AudioDemoPlayer final : private juce::TimeSliceClient
{
public:
    explicit AudioDemoPlayer(juce::TimeSliceThread& backgroundThread)
        : readThread(backgroundThread)
    {
        formatManager.registerBasicFormats();
        ringBuffer.setSize(2, kRingCapacity, false, true, true);
        readThread.addTimeSliceClient(this);
    }

    ~AudioDemoPlayer() override
    {
        releaseResources();
        readThread.removeTimeSliceClient(this);
    }

    void prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
    {
        const double safeRate = sampleRate > 0.0 ? sampleRate : 44100.0;
        const juce::ScopedLock lock(readerLock);
        hostSampleRate.store(safeRate);
        if (reader != nullptr && clipSampleRate > 0.0)
            refreshTempoDerivedValuesLocked();
    }

    void releaseResources()
    {
        playing.store(false);
        const juce::ScopedLock lock(readerLock);
        reader.reset();
        loadedFile = juce::File();
        clipName.clear();
        fifo.reset();
        srcReadPos = 0.0;
        streamEof.store(true);
        playedOutputSamples.store(0);
        positionSec.store(0.0);
        durationSec.store(0.0);
        playDurationSec.store(0.0);
        totalOutputSamples.store(0);
    }

    bool loadAudioFile(const juce::File& file, juce::String& errorOut)
    {
        if (!file.existsAsFile())
        {
            errorOut = "Berkas audio tidak ditemukan: " + file.getFileName();
            return false;
        }

        std::unique_ptr<juce::AudioFormatReader> newReader(formatManager.createReaderFor(file));
        if (newReader == nullptr || newReader->lengthInSamples <= 0 || newReader->sampleRate <= 0.0)
        {
            errorOut = "Berkas audio tidak dapat dibaca atau rusak: " + file.getFileName();
            return false;
        }

        playing.store(false);

        const juce::ScopedLock lock(readerLock);
        reader = std::move(newReader);
        loadedFile = file;
        clipName = file.getFileNameWithoutExtension().replaceCharacter('_', ' ');
        clipSampleRate = reader->sampleRate;
        clipNumChannels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));
        clipLengthSamples = reader->lengthInSamples;

        const double dur = static_cast<double>(clipLengthSamples) / clipSampleRate;
        durationSec.store(dur);
        refreshTempoDerivedValuesLocked();

        resetStreamLocked();
        fillRingChunkLocked(8192);
        return true;
    }

    bool start()
    {
        playing.store(false);
        {
            const juce::ScopedLock lock(readerLock);
            if (reader == nullptr)
                return false;
            resetStreamLocked();
            fillRingChunkLocked(8192);
        }
        playing.store(true);
        readThread.notify();
        return true;
    }

    void stop()
    {
        playing.store(false);
        const juce::ScopedLock lock(readerLock);
        resetStreamLocked();
    }

    void setLooping(bool shouldLoop) noexcept
    {
        looping.store(shouldLoop);
        if (shouldLoop && playing.load())
            readThread.notify();
    }

    bool isLooping() const noexcept { return looping.load(); }
    bool isPlaying() const noexcept { return playing.load(); }

    bool hasLoadedFile() const
    {
        const juce::ScopedLock lock(readerLock);
        return reader != nullptr && loadedFile.existsAsFile();
    }

    juce::File getLoadedFile() const
    {
        const juce::ScopedLock lock(readerLock);
        return loadedFile;
    }

    juce::String getClipName() const
    {
        const juce::ScopedLock lock(readerLock);
        return clipName;
    }

    double getPositionSeconds() const noexcept { return positionSec.load(); }
    double getDurationSeconds() const noexcept { return playDurationSec.load(); }
    double getClipDurationSeconds() const noexcept { return durationSec.load(); }

    // Rasio tempo: 1.0 = tempo asli, >1 = lebih cepat, <1 = lebih lambat.
    // Dipakai P1 (sinkron WAV ke tempo DAW). Aman dipanggil dari audio thread (atomik).
    void setTempoRatio(double ratio) noexcept
    {
        const double clamped = juce::jlimit(0.25, 4.0, ratio);
        const double prev = tempoRatio.exchange(clamped);
        if (std::abs(prev - clamped) > 1.0e-9)
            refreshTempoDerivedValuesLocked();
    }

    double getTempoRatio() const noexcept { return tempoRatio.load(); }

    float getProgressNormalized() const noexcept
    {
        const double dur = playDurationSec.load();
        if (dur <= 0.0001)
            return 0.0f;
        return static_cast<float>(juce::jlimit(0.0, 1.0, positionSec.load() / dur));
    }

    // Murni lock-free & wait-free pada audio thread.
    void renderMixInto(juce::AudioBuffer<float>& destBuffer, float gain = 1.0f)
    {
        if (!playing.load())
            return;

        const int numSamples = destBuffer.getNumSamples();
        const int destChannels = destBuffer.getNumChannels();
        if (numSamples <= 0 || destChannels <= 0)
            return;

        const int available = fifo.getNumReady();
        const int toRead = juce::jmin(numSamples, available);

        if (toRead > 0)
        {
            int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
            fifo.prepareToRead(toRead, start1, size1, start2, size2);

            auto mixSegment = [&](int ringStart, int destOffset, int count)
            {
                if (count <= 0)
                    return;
                destBuffer.addFrom(0, destOffset, ringBuffer, 0, ringStart, count, gain);
                if (destChannels >= 2)
                    destBuffer.addFrom(1, destOffset, ringBuffer, 1, ringStart, count, gain);
            };

            mixSegment(start1, 0, size1);
            mixSegment(start2, size1, size2);
            fifo.finishedRead(size1 + size2);

            const juce::int64 totalOut = totalOutputSamples.load();
            juce::int64 played = playedOutputSamples.load() + (size1 + size2);
            if (totalOut > 0)
            {
                if (looping.load())
                    played %= totalOut;
                else if (played >= totalOut)
                    played = totalOut;
            }
            playedOutputSamples.store(played);
            const double rate = hostSampleRate.load();
            positionSec.store(rate > 0.0 ? static_cast<double>(played) / rate : 0.0);
        }

        // Berhenti otomatis bila tidak loop dan seluruh data di ring buffer sudah selesai diputar
        if (!looping.load() && streamEof.load() && fifo.getNumReady() == 0)
        {
            playing.store(false);
            positionSec.store(durationSec.load());
        }
    }

private:
    static constexpr int kRingCapacity = 65536;

    int useTimeSlice() override
    {
        if (!playing.load())
            return 25;

        const juce::ScopedTryLock lock(readerLock);
        if (!lock.isLocked() || reader == nullptr)
            return 5;

        if (fifo.getFreeSpace() >= 2048)
            fillRingChunkLocked(4096);

        return (fifo.getFreeSpace() >= 4096 && (!streamEof.load() || looping.load())) ? 1 : 12;
    }

    void resetStreamLocked()
    {
        fifo.reset();
        srcReadPos = 0.0;
        smoothedRatio = tempoRatio.load();
        streamEof.store(reader == nullptr);
        playedOutputSamples.store(0);
        positionSec.store(0.0);
    }

    // Durasi & jumlah sampel output mengikuti rasio tempo (dipanggil saat rasio/sample rate berubah).
    void refreshTempoDerivedValuesLocked()
    {
        const double ratio = juce::jmax(0.25, tempoRatio.load());
        const double dur = durationSec.load();
        const double sr = hostSampleRate.load();
        playDurationSec.store(dur / ratio);
        if (sr > 0.0)
            totalOutputSamples.store(static_cast<juce::int64>(std::ceil((dur / ratio) * sr)));
    }

    void fillRingChunkLocked(int maxOutputSamples)
    {
        if (reader == nullptr || clipLengthSamples <= 0)
            return;

        const int freeSpace = fifo.getFreeSpace();
        const int targetOut = juce::jmin(maxOutputSamples, freeSpace);
        if (targetOut <= 0)
            return;

        const double rate = hostSampleRate.load();
        const double baseStep = (rate > 0.0 && clipSampleRate > 0.0) ? (clipSampleRate / rate) : 1.0;
        const double targetRatio = tempoRatio.load();
        const double smoothCoeff = rate > 0.0 ? juce::jmin(1.0, 1.0 / (rate * 0.02)) : 1.0;

        int produced = 0;
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite(targetOut, start1, size1, start2, size2);

        auto writeSample = [&](int outIdx, float l, float r)
        {
            const int ringIdx = (outIdx < size1) ? (start1 + outIdx) : (start2 + (outIdx - size1));
            ringBuffer.setSample(0, ringIdx, l);
            ringBuffer.setSample(1, ringIdx, r);
        };

        while (produced < targetOut)
        {
            if (srcReadPos >= static_cast<double>(clipLengthSamples))
            {
                if (looping.load())
                {
                    srcReadPos = std::fmod(srcReadPos, static_cast<double>(clipLengthSamples));
                    streamEof.store(false);
                }
                else
                {
                    streamEof.store(true);
                    break;
                }
            }

            const juce::int64 srcStart = static_cast<juce::int64>(srcReadPos);
            const int neededOut = targetOut - produced;
            const juce::int64 maxSrcChunk = juce::jmin<juce::int64>(
                static_cast<juce::int64>(std::ceil(neededOut * baseStep * juce::jmax(1.0, targetRatio))) + 4,
                juce::jmin<juce::int64>(8192, clipLengthSamples - srcStart));

            if (maxSrcChunk <= 0)
            {
                if (!looping.load())
                {
                    streamEof.store(true);
                    break;
                }
                srcReadPos = 0.0;
                continue;
            }

            if (srcScratch.getNumSamples() < static_cast<int>(maxSrcChunk))
                srcScratch.setSize(2, static_cast<int>(maxSrcChunk), false, false, true);

            const int readCount = static_cast<int>(maxSrcChunk);
            reader->read(&srcScratch, 0, readCount, srcStart, true, clipNumChannels > 1);
            const float* ch0 = srcScratch.getReadPointer(0);
            const float* ch1 = clipNumChannels > 1 ? srcScratch.getReadPointer(1) : ch0;

            while (produced < targetOut)
            {
                const double localPos = srcReadPos - static_cast<double>(srcStart);
                const int i0 = static_cast<int>(localPos);
                if (i0 < 0 || i0 >= readCount)
                    break;
                const int i1 = juce::jmin(readCount - 1, i0 + 1);
                const float frac = static_cast<float>(localPos - static_cast<double>(i0));

                const float sL = ch0[i0] + (ch0[i1] - ch0[i0]) * frac;
                const float sR = ch1[i0] + (ch1[i1] - ch1[i0]) * frac;
                writeSample(produced++, sL, sR);
                // Ramp halus rasio tempo per sampel supaya perubahan BPM host tidak menimbulkan klik.
                smoothedRatio += (targetRatio - smoothedRatio) * smoothCoeff;
                srcReadPos += baseStep * juce::jmax(0.01, smoothedRatio);

                if (srcReadPos >= static_cast<double>(clipLengthSamples))
                    break;
            }
        }

        fifo.finishedWrite(produced);
    }

    juce::TimeSliceThread& readThread;
    juce::AudioFormatManager formatManager;
    mutable juce::CriticalSection readerLock;

    std::unique_ptr<juce::AudioFormatReader> reader;
    juce::AudioBuffer<float> srcScratch { 2, 4096 };
    juce::AudioBuffer<float> ringBuffer;
    juce::AbstractFifo fifo { kRingCapacity };

    juce::File loadedFile;
    juce::String clipName;
    double clipSampleRate = 44100.0;
    int clipNumChannels = 2;
    juce::int64 clipLengthSamples = 0;
    double srcReadPos = 0.0;

    std::atomic<double> hostSampleRate { 44100.0 };
    std::atomic<double> tempoRatio { 1.0 };
    std::atomic<double> playDurationSec { 0.0 };
    double smoothedRatio = 1.0;
    std::atomic<bool> playing { false };
    std::atomic<bool> looping { false };
    std::atomic<bool> streamEof { true };
    std::atomic<juce::int64> playedOutputSamples { 0 };
    std::atomic<juce::int64> totalOutputSamples { 0 };
    std::atomic<double> positionSec { 0.0 };
    std::atomic<double> durationSec { 0.0 };
};
