#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <cmath>

// Geometri piano 88 tuts (A0 - C8, MIDI 21 - 108): 52 tuts putih + 36 tuts hitam.
// Fungsi di sini murni (tanpa state UI) supaya mudah diuji headless dan hasilnya identik di Windows/macOS.
namespace PianoKeyboardGeometry
{
    inline constexpr int kLowestNote = 21;   // A0
    inline constexpr int kHighestNote = 108; // C8
    inline constexpr int kWhiteKeyCount = 52;
    inline constexpr int kBlackKeyCount = 36;
    inline constexpr int kKeyCount = kWhiteKeyCount + kBlackKeyCount; // 88

    inline bool isValidNote(int midiNote) noexcept
    {
        return midiNote >= kLowestNote && midiNote <= kHighestNote;
    }

    inline bool isBlackKey(int midiNote) noexcept
    {
        if (!isValidNote(midiNote))
            return false;
        switch (midiNote % 12)
        {
            case 1: case 3: case 6: case 8: case 10:
                return true;
            default:
                return false;
        }
    }

    inline bool isWhiteKey(int midiNote) noexcept
    {
        return isValidNote(midiNote) && !isBlackKey(midiNote);
    }

    // Indeks tuts putih (0..51) untuk nada; -1 bila bukan tuts putih pada jangkauan 88 tuts.
    inline int whiteIndexForMidi(int midiNote) noexcept
    {
        if (!isWhiteKey(midiNote))
            return -1;
        int index = 0;
        for (int n = kLowestNote; n < midiNote; ++n)
            if (!isBlackKey(n))
                ++index;
        return index;
    }

    // Nada untuk indeks tuts putih (0..51); -1 bila di luar jangkauan.
    inline int midiForWhiteIndex(int whiteIndex) noexcept
    {
        if (whiteIndex < 0 || whiteIndex >= kWhiteKeyCount)
            return -1;
        int seen = 0;
        for (int n = kLowestNote; n <= kHighestNote; ++n)
        {
            if (isBlackKey(n))
                continue;
            if (seen == whiteIndex)
                return n;
            ++seen;
        }
        return -1;
    }

    // Indeks tuts putih di sebelah kiri tuts hitam (dipakai untuk memosisikan tuts hitam).
    inline int whiteIndexLeftOf(int blackNote) noexcept
    {
        if (!isBlackKey(blackNote))
            return -1;
        int index = 0;
        for (int n = kLowestNote; n < blackNote; ++n)
            if (!isBlackKey(n))
                ++index;
        return index - 1;
    }

    inline float whiteKeyWidth(juce::Rectangle<float> area) noexcept
    {
        return area.getWidth() / static_cast<float>(kWhiteKeyCount);
    }

    inline float blackKeyWidth(juce::Rectangle<float> area) noexcept
    {
        return whiteKeyWidth(area) * 0.62f;
    }

    inline float blackKeyHeight(juce::Rectangle<float> area) noexcept
    {
        return area.getHeight() * 0.62f;
    }

    inline juce::Rectangle<float> whiteKeyRect(juce::Rectangle<float> area, int whiteIndex) noexcept
    {
        if (whiteIndex < 0 || whiteIndex >= kWhiteKeyCount)
            return {};
        const float w = whiteKeyWidth(area);
        return { area.getX() + static_cast<float>(whiteIndex) * w, area.getY(), w, area.getHeight() };
    }

    inline juce::Rectangle<float> blackKeyRect(juce::Rectangle<float> area, int blackNote) noexcept
    {
        if (!isBlackKey(blackNote))
            return {};
        const float w = whiteKeyWidth(area);
        const float bw = blackKeyWidth(area);
        const int leftWhite = whiteIndexLeftOf(blackNote);
        const float centreX = area.getX() + static_cast<float>(leftWhite + 1) * w;
        return { centreX - bw * 0.5f, area.getY(), bw, blackKeyHeight(area) };
    }

    // Persegi tuts untuk nada apa pun (putih atau hitam); kosong di luar jangkauan.
    inline juce::Rectangle<float> pianoKeyRect(juce::Rectangle<float> area, int midiNote) noexcept
    {
        if (!isValidNote(midiNote))
            return {};
        if (isBlackKey(midiNote))
            return blackKeyRect(area, midiNote);
        return whiteKeyRect(area, whiteIndexForMidi(midiNote));
    }

    // Titik -> nada MIDI. Tuts hitam diprioritaskan karena digambar menumpuk di atas tuts putih.
    // Mengembalikan -1 bila titik di luar area piano.
    inline int midiNoteAtPoint(juce::Rectangle<float> area, juce::Point<float> point) noexcept
    {
        if (!area.contains(point))
            return -1;

        // Cek tuts hitam dulu.
        const bool inBlackHeight = point.y <= area.getY() + blackKeyHeight(area);
        if (inBlackHeight)
        {
            for (int n = kLowestNote; n <= kHighestNote; ++n)
            {
                if (!isBlackKey(n))
                    continue;
                if (blackKeyRect(area, n).contains(point))
                    return n;
            }
        }

        const float w = whiteKeyWidth(area);
        if (w <= 0.0f)
            return -1;
        int whiteIndex = static_cast<int>(std::floor((point.x - area.getX()) / w));
        whiteIndex = juce::jlimit(0, kWhiteKeyCount - 1, whiteIndex);
        return midiForWhiteIndex(whiteIndex);
    }
}
