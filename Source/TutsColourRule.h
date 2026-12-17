#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Aturan murni (tanpa UI) untuk dua hal yang dipakai tampilan tuts:
// 1. Kategori warna tuts: oktaf pertama = variasi, oktaf kedua = artikulasi, selebihnya netral.
// 2. Frekuensi nada berdasarkan acuan A4 yang dapat diatur (baku 440 Hz).
// Dipisah dalam header supaya mudah diuji headless dan hasilnya sama di Windows maupun macOS.
namespace TutsColourRule
{
    enum class Kategori
    {
        Variasi,
        Artikulasi,
        Netral
    };

    inline Kategori kategoriFor(int slotOctave, int midiNote, int lowestNote) noexcept
    {
        // Pad teknik (oktaf 0) selalu dianggap artikulasi.
        if (slotOctave == 0)
            return Kategori::Artikulasi;

        const int band = lowestNote > 0 ? juce::jmax(0, (midiNote - lowestNote) / 12) : 0;
        if (band <= 0)
            return Kategori::Variasi;
        if (band == 1)
            return Kategori::Artikulasi;
        return Kategori::Netral;
    }

    inline double noteFrequencyHz(int midiNote, double a4Hz) noexcept
    {
        return a4Hz * std::pow(2.0, (static_cast<double>(midiNote) - 69.0) / 12.0);
    }

    inline juce::String formatFrequency(double hz)
    {
        return juce::String(hz, 2).replaceCharacter('.', ',') + " Hz";
    }

    // Versi ringkas untuk tuts sempit: tanpa desimal bila 100 Hz ke atas.
    inline juce::String formatFrequencyCompact(double hz)
    {
        if (hz >= 100.0)
            return juce::String(juce::roundToInt(hz)) + " Hz";
        return juce::String(hz, 1).replaceCharacter('.', ',') + " Hz";
    }

    // Nama nada baku (mis. "C3") untuk rujukan profesional.
    inline juce::String noteName(int midiNote)
    {
        return juce::MidiMessage::getMidiNoteName(midiNote, true, true, 3);
    }
}
