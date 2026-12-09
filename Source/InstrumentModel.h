#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <vector>

enum class Laras
{
    Slendro = 0,
    Pelog = 1
};

enum class VariationMode
{
    RoundRobin = 0,
    Random = 1,
    Manual = 2
};

enum class VelocityLayer
{
    Any = 0,
    Soft = 1,
    Medium = 2,
    Hard = 3
};

enum class InstrumentId
{
    Kendang = 0,
    Slompret,
    Gong,
    Kethuk,
    Angklung,
    Bonang,
    Ketipung,
    Senggak,
    Lainnya,   // alat tambahan: semua nama instrumen di sesi yang bukan bawaan
    Count
};

struct InstrumentInfo
{
    InstrumentId id;
    const char* displayName;
    const char* folderName;
    const char* category;
    bool usesLarasScale;
};

struct NoteSlotInfo
{
    int midiNote = 48;
    juce::String keyId;       // e.g. "1_1", "2_5", or "01"
    juce::String label;       // e.g. "1", "5", or file stem
    int octave = 1;           // 1..3 for melodic instruments
};

namespace InstrumentModel
{
    inline constexpr int kInstrumentCount = static_cast<int>(InstrumentId::Count);

    inline const std::array<InstrumentInfo, kInstrumentCount>& getAllInstruments()
    {
        static const std::array<InstrumentInfo, kInstrumentCount> instruments {{
            { InstrumentId::Kendang,  "Kendang",  "kendang",  "Perkusi Kulit",     false },
            { InstrumentId::Slompret, "Slompret", "slompret", "Tiup Melodis",      true  },
            { InstrumentId::Gong,     "Gong",     "gong",     "Kolotomis",         false },
            { InstrumentId::Kethuk,   "Kenong",   "kenong",   "Kolotomis",         false },
            { InstrumentId::Angklung, "Angklung", "angklung", "Bambu Melodis",     true  },
            { InstrumentId::Bonang,   "Bonang",   "bonang",   "Pencon Melodis",    true  },
            { InstrumentId::Ketipung, "Ketipung", "ketipung", "Perkusi Kulit",     false },
            { InstrumentId::Senggak,  "Senggak",  "senggak",  "Vokal Tradisi",     false },
            { InstrumentId::Lainnya,  "Lainnya",  "lainnya",  "Alat Tambahan",     false }
        }};
        return instruments;
    }

    inline const InstrumentInfo& getInfo(InstrumentId id)
    {
        const int idx = juce::jlimit(0, kInstrumentCount - 1, static_cast<int>(id));
        return getAllInstruments()[static_cast<size_t>(idx)];
    }

    // 3-octave scale slots mapped to MIDI white keys without 12-TET pitch shifting.
    // Slendro: 5 notes per octave (1, 2, 3, 5, 6) x 3 octaves = 15 slots.
    // Pelog:   7 notes per octave (1, 2, 3, 4, 5, 6, 7) x 3 octaves = 21 slots.
    inline std::vector<NoteSlotInfo> getLarasSlots(Laras laras)
    {
        std::vector<NoteSlotInfo> slots;

        if (laras == Laras::Slendro)
        {
            static constexpr int offsets[5] = { 0, 2, 4, 7, 9 }; // C, D, E, G, A
            static constexpr const char* degrees[5] = { "1", "2", "3", "5", "6" };

            for (int oct = 0; oct < 3; ++oct)
            {
                const int baseMidi = 48 + oct * 12; // C3, C4, C5
                for (int i = 0; i < 5; ++i)
                {
                    NoteSlotInfo slot;
                    slot.midiNote = baseMidi + offsets[i];
                    slot.octave = oct + 1;
                    slot.label = degrees[i];
                    slot.keyId = juce::String(slot.octave) + "_" + slot.label;
                    slots.push_back(slot);
                }
            }
        }
        else
        {
            static constexpr int offsets[7] = { 0, 2, 4, 5, 7, 9, 11 }; // C, D, E, F, G, A, B
            static constexpr const char* degrees[7] = { "1", "2", "3", "4", "5", "6", "7" };

            for (int oct = 0; oct < 3; ++oct)
            {
                const int baseMidi = 48 + oct * 12; // C3, C4, C5
                for (int i = 0; i < 7; ++i)
                {
                    NoteSlotInfo slot;
                    slot.midiNote = baseMidi + offsets[i];
                    slot.octave = oct + 1;
                    slot.label = degrees[i];
                    slot.keyId = juce::String(slot.octave) + "_" + slot.label;
                    slots.push_back(slot);
                }
            }
        }

        return slots;
    }

    // Nama di Excel ditulis bebas (Kendhang/Kendang, Kethuk/Kenong, Kempul, Selompret ...).
    // Samakan ejaan dulu (dh->d, th->t), lalu cocokkan dengan daftar nama tiap instrumen.
    inline bool sessionNameMatchesInstrument(InstrumentId id, const juce::String& rawName)
    {
        const juce::String n = rawName.trim().toLowerCase().replace("dh", "d").replace("th", "t");
        if (n.isEmpty())
            return false;

        if (id == InstrumentId::Lainnya)
        {
            if (n == "demo")
                return false;
            for (int i = 0; i < static_cast<int>(InstrumentId::Lainnya); ++i)
                if (sessionNameMatchesInstrument(static_cast<InstrumentId>(i), rawName))
                    return false;
            return true;
        }

        // "Kendang Ketipung" milik Ketipung saja.
        if (n.contains("ketipung"))
            return id == InstrumentId::Ketipung;

        switch (id)
        {
            case InstrumentId::Kendang:  return n.contains("kendang");
            case InstrumentId::Slompret: return n.contains("slompret") || n.contains("selompret");
            case InstrumentId::Gong:     return n.contains("gong") || n.contains("kempul");
            case InstrumentId::Kethuk:   return n.contains("kenong") || n.contains("ketuk");
            case InstrumentId::Angklung: return n.contains("angklung");
            case InstrumentId::Bonang:   return n.contains("bonang");
            case InstrumentId::Senggak:  return n.contains("senggak");
            default: break;
        }
        return false;
    }
}
