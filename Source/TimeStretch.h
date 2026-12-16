#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

// WSOLA (Waveform Similarity Overlap-Add) sederhana tanpa alokasi di audio thread.
// Dipakai untuk mengulur/memampatkan rekaman mengikuti tempo tanpa mengubah nada.
namespace SadalarasTimeStretch
{
    constexpr int kFrameLength = 2048; // ~46 ms @44.1k
    constexpr int kHopLength = kFrameLength / 2;
    constexpr int kSearchRadius = 256;

    inline float hannWeight(int indexInFrame) noexcept
    {
        static const auto table = []()
        {
            std::array<float, kFrameLength> t {};
            for (int i = 0; i < kFrameLength; ++i)
                t[static_cast<size_t>(i)] = static_cast<float>(
                    0.5 - 0.5 * std::cos(2.0 * juce::MathConstants<double>::pi * (i + 0.5) / kFrameLength));
            return t;
        }();
        if (indexInFrame < 0 || indexInFrame >= kFrameLength)
            return 0.0f;
        return table[static_cast<size_t>(indexInFrame)];
    }

    // Mencari offset (delta) di sekitar nominalStart agar potongan sumber paling mirip
    // dengan kelanjutan alami frame sebelumnya (naturalStart), sehingga sambungan halus
    // dan tidak menimbulkan klik/phasiness.
    inline int findBestCorrelationOffset(const juce::AudioBuffer<float>& src,
                                         int naturalStart,
                                         int nominalStart,
                                         int corrLen,
                                         int searchRadius) noexcept
    {
        const int numSamples = src.getNumSamples();
        const int numChannels = src.getNumChannels();
        if (numSamples <= 4 || numChannels <= 0 || corrLen <= 0)
            return 0;

        naturalStart = juce::jlimit(0, numSamples - 1, naturalStart);
        const int maxCorr = juce::jmin(corrLen, numSamples - naturalStart);
        constexpr int stride = 2;
        const int terms = maxCorr / stride;
        if (terms < 8)
            return 0;

        const int chR = numChannels > 1 ? 1 : 0;
        auto monoAt = [&src, chR, numSamples](int idx) noexcept -> float
        {
            if (idx < 0 || idx >= numSamples)
                return 0.0f;
            return 0.5f * (src.getSample(0, idx) + src.getSample(chR, idx));
        };

        const int lo = juce::jmax(-searchRadius, -nominalStart);
        const int hi = juce::jmin(searchRadius, numSamples - maxCorr - nominalStart);
        if (hi < lo)
            return 0;

        float bestScore = -1.0e30f;
        int bestDelta = 0;
        for (int delta = lo; delta <= hi; ++delta)
        {
            const int cand = nominalStart + delta;
            float score = 0.0f;
            for (int t = 0; t < terms; ++t)
            {
                const int off = t * stride;
                score += monoAt(cand + off) * monoAt(naturalStart + off);
            }
            if (score > bestScore)
            {
                bestScore = score;
                bestDelta = delta;
            }
        }
        return bestDelta;
    }

    // Versi offline (khusus tes / utilitas): ulur seluruh buffer dengan rasio kecepatan
    // speedRatio (>1 = lebih cepat/pendek, <1 = lebih lambat/panjang) sambil menjaga nada.
    inline juce::AudioBuffer<float> stretchBuffer(const juce::AudioBuffer<float>& src, double speedRatio)
    {
        const int numChannels = src.getNumChannels();
        const int srcLen = src.getNumSamples();
        if (srcLen <= 0 || numChannels <= 0)
            return {};

        const double ratio = juce::jlimit(0.25, 4.0, speedRatio);
        const int outLen = juce::jmax(1, static_cast<int>(std::ceil(static_cast<double>(srcLen) / ratio)));
        juce::AudioBuffer<float> out(numChannels, outLen);
        out.clear();

        int prevStart = 0;
        for (int frame = 0; frame * kHopLength < outLen; ++frame)
        {
            int frameStart = 0;
            if (frame > 0)
            {
                const int natural = prevStart + kHopLength;
                const int nominal = static_cast<int>(std::llround(prevStart + kHopLength * ratio));
                const int delta = findBestCorrelationOffset(src, natural, nominal, kHopLength / 2, kSearchRadius);
                frameStart = juce::jlimit(0, juce::jmax(0, srcLen - 1), nominal + delta);
            }

            const int outBase = frame * kHopLength;
            for (int i = 0; i < kFrameLength && outBase + i < outLen; ++i)
            {
                const int srcIdx = frameStart + i;
                if (srcIdx >= srcLen)
                    break;
                // Frame pertama: paruh pertama tanpa fade-in supaya serangan tidak melemah.
                const float w = (frame == 0 && i < kHopLength) ? 1.0f : hannWeight(i);
                for (int ch = 0; ch < numChannels; ++ch)
                    out.addSample(ch, outBase + i, src.getSample(ch, srcIdx) * w);
            }
            prevStart = frameStart;
        }
        return out;
    }
}
