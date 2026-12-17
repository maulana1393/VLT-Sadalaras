#pragma once

#include <juce_graphics/juce_graphics.h>

namespace SadalarasPalette
{
    // Flagship Nusantara Studio: Dark Ebony / Teak + Brushed Brass
    inline const juce::Colour background   { 0xff121114 }; // Deep warm ebony
    inline const juce::Colour surface      { 0xff1c1b20 }; // Elevated dark teak panel
    inline const juce::Colour surfaceInner { 0xff17161b }; // Recessed hardware well
    inline const juce::Colour border       { 0xff332f38 }; // Warm metallic hairline
    inline const juce::Colour brassBorder  { 0xff705734 }; // Brushed brass framing accent
    inline const juce::Colour knobBody     { 0xff26242b };
    inline const juce::Colour trackOff     { 0xff36323d };

    inline const juce::Colour accent       { 0xffe59a3c }; // Gamelan gold
    inline const juce::Colour focusRing    { 0xfff5cf83 };
    inline const juce::Colour error        { 0xffe05a67 }; // Recording / clip / error red
    inline const juce::Colour okGreen      { 0xff52b788 };

    inline const juce::Colour textPrimary  { 0xfff2efe9 }; // Warm ivory
    inline const juce::Colour textMuted    { 0xffb8b4be }; // > 7:1 contrast on dark ebony
    inline const juce::Colour textDark     { 0xff141215 };

    // Illustration tones for fallback vector placeholders
    inline const juce::Colour bronzeLight  { 0xffd9a75c };
    inline const juce::Colour bronzeDark   { 0xff8c6230 };
    inline const juce::Colour woodLight    { 0xff9e6b43 };
    inline const juce::Colour woodDark     { 0xff5e3a21 };
    inline const juce::Colour bamboo       { 0xffc7a96b };

    // Octave visual color accents (Octave 1 Low -> Octave 2 Mid -> Octave 3 High)
    inline const juce::Colour octave1      { 0xffc66e3d }; // Deep bronze
    inline const juce::Colour octave2      { 0xffe59a3c }; // Gamelan gold
    inline const juce::Colour octave3      { 0xfff5d482 }; // Bright amber

    // Penanda kategori pad pada tampilan tuts:
    // kuning = oktaf variasi, putih = oktaf artikulasi.
    inline const juce::Colour kuningVariasi { 0xfff0c04a };
    inline const juce::Colour putihArtikulasi { 0xfff9f7f2 };
    inline const juce::Colour tutsNetral   { 0xffb9b3a6 };
}
