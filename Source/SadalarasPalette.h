#pragma once

#include <juce_graphics/juce_graphics.h>

namespace SadalarasPalette
{
    inline const juce::Colour background   { 0xff16181d };
    inline const juce::Colour surface      { 0xff20242c };
    inline const juce::Colour surfaceInner { 0xff1c2028 };
    inline const juce::Colour border       { 0xff2e3440 };
    inline const juce::Colour knobBody     { 0xff272c36 };
    inline const juce::Colour trackOff     { 0xff353c4a };

    inline const juce::Colour accent       { 0xffe59a3c };
    inline const juce::Colour focusRing    { 0xfff3c677 };
    inline const juce::Colour error        { 0xffe06c75 };

    inline const juce::Colour textPrimary  { 0xffeceff4 };
    inline const juce::Colour textMuted    { 0xffb3bdc9 }; // > 7:1 contrast on background/surface
    inline const juce::Colour textDark     { 0xff16181d };

    // Illustration tones for fallback vector placeholders
    inline const juce::Colour bronzeLight  { 0xffd4a259 };
    inline const juce::Colour bronzeDark   { 0xff8c6230 };
    inline const juce::Colour woodLight    { 0xff9e6b43 };
    inline const juce::Colour woodDark     { 0xff5e3a21 };
    inline const juce::Colour bamboo       { 0xffc7a96b };

    // Octave visual color accents (Octave 1 Low -> Octave 2 Mid -> Octave 3 High)
    inline const juce::Colour octave1      { 0xffc26d3a }; // Deep bronze
    inline const juce::Colour octave2      { 0xffe59a3c }; // Gamelan gold
    inline const juce::Colour octave3      { 0xfff3cf7a }; // Bright amber
}
