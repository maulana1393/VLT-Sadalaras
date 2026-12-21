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
    inline constexpr const char* kDefaultLayoutSetting = "piano88";

    inline juce::String defaultLayoutSetting(const juce::String& saved)
    {
        return saved.isEmpty() ? juce::String(kDefaultLayoutSetting) : saved;
    }

    inline int clampPianoRangeStart(int startNote) noexcept
    {
        constexpr int notesPerRange = 36;
        constexpr int maxStart = kHighestNote - notesPerRange + 1;
        return juce::jlimit(kLowestNote, maxStart, startNote);
    }

    inline int clampPianoOctaveShift(int octaveShift) noexcept
    {
        constexpr int maxShift = (kHighestNote - kLowestNote) / 12;
        return juce::jlimit(0, maxShift, octaveShift);
    }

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

    inline juce::Rectangle<float> pianoRangeKeyRect(juce::Rectangle<float> area, int rangeStart, int midiNote) noexcept
    {
        rangeStart = clampPianoRangeStart(rangeStart);
        const int rangeEnd = juce::jmin(kHighestNote, rangeStart + 35);
        if (midiNote < rangeStart || midiNote > rangeEnd || area.isEmpty())
            return {};

        int whiteCount = 0;
        for (int note = rangeStart; note <= rangeEnd; ++note)
            if (isWhiteKey(note)) ++whiteCount;
        const float whiteWidth = area.getWidth() / static_cast<float>(juce::jmax(1, whiteCount));
        auto whiteIndex = [rangeStart](int note)
        {
            int index = 0;
            for (int n = rangeStart; n < note; ++n)
                if (isWhiteKey(n)) ++index;
            return index;
        };
        if (isBlackKey(midiNote))
        {
            const int leftWhite = whiteIndex(midiNote) - 1;
            const float bw = whiteWidth * 0.62f;
            const float cx = area.getX() + static_cast<float>(leftWhite + 1) * whiteWidth;
            return { cx - bw * 0.5f, area.getY(), bw, area.getHeight() * 0.62f };
        }
        return { area.getX() + static_cast<float>(whiteIndex(midiNote)) * whiteWidth,
                 area.getY(), whiteWidth, area.getHeight() };
    }

    inline int pianoRangeMidiNoteAtPoint(juce::Rectangle<float> area, int rangeStart, juce::Point<float> point) noexcept
    {
        rangeStart = clampPianoRangeStart(rangeStart);
        const int rangeEnd = juce::jmin(kHighestNote, rangeStart + 35);
        if (!area.contains(point)) return -1;
        for (int n = rangeStart; n <= rangeEnd; ++n)
            if (isBlackKey(n) && pianoRangeKeyRect(area, rangeStart, n).contains(point)) return n;
        int count = 0;
        for (int n = rangeStart; n <= rangeEnd; ++n) if (isWhiteKey(n)) ++count;
        const float w = area.getWidth() / static_cast<float>(juce::jmax(1, count));
        const int wi = juce::jlimit(0, count - 1, static_cast<int>((point.x - area.getX()) / w));
        int seen = 0;
        for (int n = rangeStart; n <= rangeEnd; ++n)
            if (isWhiteKey(n) && seen++ == wi) return n;
        return -1;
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
