#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <atomic>
#include <cmath>
#include <memory>

// Pemutar audio streaming dari disk (real-time safe) untuk Demo rekaman panjang dan pratinjau Sesi Excel.
class AudioDemoPlayer
{
public:
    explicit AudioDemoPlayer(juce::TimeSliceThread& backgroundThread)
        : readThread(backgroundThread)
    {
        formatManager.registerBasicFormats();
    }

    ~AudioDemoPlayer()
    {
        releaseResources();
    }

    void prepareToPlay(double sampleRate, int samplesPerBlock)
    {
        const double safeRate = sampleRate > 0.0 ? sampleRate : 44100.0;
        const int safeBlock = juce::jmax(256, samplesPerBlock);

        std::unique_ptr<juce::ResamplingAudioSource> oldResampler;
        std::unique_ptr<juce::BufferingAudioSource> oldBuffering;
        std::unique_ptr<juce::AudioFormatReaderSource> oldReader;
        {
            const juce::SpinLock::ScopedLockType lock(sourceLock);
            hostSampleRate = safeRate;
            maxBlockSize = safeBlock;
            scratchBuffer.setSize(2, safeBlock, false, true, true);
            if (resamplingSource != nullptr && clipSampleRate > 0.0)
            {
                resamplingSource->setResamplingRatio(clipSampleRate / hostSampleRate);
                resamplingSource->prepareToPlay(maxBlockSize, hostSampleRate);
                totalOutputSamples = static_cast<juce::int64>(std::ceil(durationSec.load() * hostSampleRate));
            }
        }
    }

    void releaseResources()
    {
        playing.store(false);
        std::unique_ptr<juce::ResamplingAudioSource> oldResampler;
        std::unique_ptr<juce::BufferingAudioSource> oldBuffering;
        std::unique_ptr<juce::AudioFormatReaderSource> oldReader;
        {
            const juce::SpinLock::ScopedLockType lock(sourceLock);
            if (resamplingSource != nullptr)
                resamplingSource->releaseResources();
            oldResampler = std::move(resamplingSource);
            oldBuffering = std::move(bufferingSource);
            oldReader    = std::move(readerSource);
            playedOutputSamples = 0;
            positionSec.store(0.0);
        }
    }

    bool loadAudioFile(const juce::File& file, juce::String& errorOut)
    {
        if (!file.existsAsFile())
        {
            errorOut = "Berkas audio tidak ditemukan: " + file.getFileName();
            return false;
        }

        std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
        if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
        {
            errorOut = "Berkas audio tidak dapat dibaca atau rusak: " + file.getFileName();
            return false;
        }

        const double srcRate = reader->sampleRate;
        const double dur = static_cast<double>(reader->lengthInSamples) / srcRate;
        const int numCh = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));

        auto newReaderSource = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
        newReaderSource->setLooping(looping.load());

        const int readAhead = 32768;
        auto newBuffering = std::make_unique<juce::BufferingAudioSource>(
            newReaderSource.get(), readThread, false, readAhead, numCh, true);
        auto newResampler = std::make_unique<juce::ResamplingAudioSource>(
            newBuffering.get(), false, 2);

        double rateNow = 44100.0;
        int blockNow = 512;
        {
            const juce::SpinLock::ScopedLockType lock(sourceLock);
            rateNow = hostSampleRate;
            blockNow = maxBlockSize;
        }

        newResampler->setResamplingRatio(srcRate / rateNow);
        newResampler->prepareToPlay(blockNow, rateNow);

        playing.store(false);

        std::unique_ptr<juce::ResamplingAudioSource> oldResampler;
        std::unique_ptr<juce::BufferingAudioSource> oldBuffering;
        std::unique_ptr<juce::AudioFormatReaderSource> oldReader;
        {
            const juce::SpinLock::ScopedLockType lock(sourceLock);
            if (resamplingSource != nullptr)
                resamplingSource->releaseResources();
            oldResampler = std::move(resamplingSource);
            oldBuffering = std::move(bufferingSource);
            oldReader    = std::move(readerSource);

            readerSource     = std::move(newReaderSource);
            bufferingSource  = std::move(newBuffering);
            resamplingSource = std::move(newResampler);
            loadedFile       = file;
            clipName         = file.getFileNameWithoutExtension().replaceCharacter('_', ' ');
            clipSampleRate   = srcRate;
            clipNumChannels  = numCh;
            durationSec.store(dur);
            positionSec.store(0.0);
            playedOutputSamples = 0;
            totalOutputSamples = static_cast<juce::int64>(std::ceil(dur * rateNow));
            if (scratchBuffer.getNumSamples() < blockNow)
                scratchBuffer.setSize(2, blockNow, false, true, true);
        }

        // Old sources destroyed outside spinlock
        return true;
    }

    bool start()
    {
        const juce::SpinLock::ScopedLockType lock(sourceLock);
        if (readerSource == nullptr || resamplingSource == nullptr)
            return false;

        readerSource->setLooping(looping.load());
        readerSource->setNextReadPosition(0);
        resamplingSource->flushBuffers();
        playedOutputSamples = 0;
        positionSec.store(0.0);
        playing.store(true);
        return true;
    }

    void stop()
    {
        playing.store(false);
        const juce::SpinLock::ScopedLockType lock(sourceLock);
        if (readerSource != nullptr)
            readerSource->setNextReadPosition(0);
        if (resamplingSource != nullptr)
            resamplingSource->flushBuffers();
        playedOutputSamples = 0;
        positionSec.store(0.0);
    }

    void setLooping(bool shouldLoop)
    {
        looping.store(shouldLoop);
        const juce::SpinLock::ScopedLockType lock(sourceLock);
        if (readerSource != nullptr)
            readerSource->setLooping(shouldLoop);
    }

    bool isLooping() const noexcept { return looping.load(); }
    bool isPlaying() const noexcept { return playing.load(); }

    bool hasLoadedFile() const
    {
        const juce::SpinLock::ScopedLockType lock(sourceLock);
        return readerSource != nullptr && loadedFile.existsAsFile();
    }

    juce::File getLoadedFile() const
    {
        const juce::SpinLock::ScopedLockType lock(sourceLock);
        return loadedFile;
    }

    juce::String getClipName() const
    {
        const juce::SpinLock::ScopedLockType lock(sourceLock);
        return clipName;
    }

    double getPositionSeconds() const noexcept { return positionSec.load(); }
    double getDurationSeconds() const noexcept { return durationSec.load(); }

    float getProgressNormalized() const noexcept
    {
        const double dur = durationSec.load();
        if (dur <= 0.0001)
            return 0.0f;
        return static_cast<float>(juce::jlimit(0.0, 1.0, positionSec.load() / dur));
    }

    // Real-time safe: tidak pernah mengalokasi memori, hanya try-lock dan mix ke destBuffer.
    void renderMixInto(juce::AudioBuffer<float>& destBuffer, float gain = 1.0f)
    {
        if (!playing.load())
            return;

        const juce::SpinLock::ScopedTryLockType lock(sourceLock);
        if (!lock.isLocked() || resamplingSource == nullptr || readerSource == nullptr)
            return;

        const int totalBlock = destBuffer.getNumSamples();
        const int destChannels = destBuffer.getNumChannels();
        if (totalBlock <= 0 || destChannels <= 0 || scratchBuffer.getNumSamples() <= 0)
            return;

        int offset = 0;
        while (offset < totalBlock && playing.load())
        {
            const int chunk = juce::jmin(totalBlock - offset, scratchBuffer.getNumSamples());
            scratchBuffer.clear(0, chunk);

            juce::AudioSourceChannelInfo info(&scratchBuffer, 0, chunk);
            resamplingSource->getNextAudioBlock(info);

            int toMix = chunk;
            const bool loopNow = looping.load();
            if (!loopNow && totalOutputSamples > 0)
            {
                const juce::int64 remaining = totalOutputSamples - playedOutputSamples;
                if (remaining <= 0)
                {
                    playing.store(false);
                    positionSec.store(durationSec.load());
                    break;
                }
                toMix = static_cast<int>(juce::jmin<juce::int64>(chunk, remaining));
            }

            if (destChannels >= 2)
            {
                destBuffer.addFrom(0, offset, scratchBuffer, 0, 0, toMix, gain);
                const int srcR = clipNumChannels > 1 ? 1 : 0;
                destBuffer.addFrom(1, offset, scratchBuffer, srcR, 0, toMix, gain);
            }
            else
            {
                destBuffer.addFrom(0, offset, scratchBuffer, 0, 0, toMix, gain);
            }

            playedOutputSamples += toMix;
            if (totalOutputSamples > 0)
            {
                if (loopNow)
                    playedOutputSamples %= totalOutputSamples;
                else if (playedOutputSamples >= totalOutputSamples)
                {
                    playing.store(false);
                    positionSec.store(durationSec.load());
                    break;
                }
            }

            positionSec.store(static_cast<double>(playedOutputSamples) / hostSampleRate);
            offset += chunk;
        }
    }

private:
    juce::TimeSliceThread& readThread;
    juce::AudioFormatManager formatManager;
    mutable juce::SpinLock sourceLock;

    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    std::unique_ptr<juce::BufferingAudioSource> bufferingSource;
    std::unique_ptr<juce::ResamplingAudioSource> resamplingSource;
    juce::AudioBuffer<float> scratchBuffer { 2, 1024 };

    juce::File loadedFile;
    juce::String clipName;
    double hostSampleRate = 44100.0;
    double clipSampleRate = 44100.0;
    int clipNumChannels = 2;
    int maxBlockSize = 1024;
    juce::int64 playedOutputSamples = 0;
    juce::int64 totalOutputSamples = 0;

    std::atomic<bool> playing { false };
    std::atomic<bool> looping { false };
    std::atomic<double> positionSec { 0.0 };
    std::atomic<double> durationSec { 0.0 };
};
