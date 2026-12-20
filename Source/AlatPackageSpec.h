#pragma once

#include <juce_core/juce_core.h>
#include "SessionTemplate.h"

// ---------------------------------------------------------------------------
// Format paket alat VLT Sadalaras (.vltalat) — v2
//
// Berkas zip dengan isi:
//   manifest.xml  — metadata alat (WAJIB)
//   alat.csv      — baris sesi / pad (WAJIB)
//   rekaman/*     — berkas audio (opsional)
//   foto.<ext>    — foto alat (opsional)
//
// manifest.xml:
//   <VltAlatPackage version="2" name="..." category="..." laras="..."
//                   recorder="..." notes="..." createdAt="...">
//     <Pad name="..." />
//   </VltAlatPackage>
// ---------------------------------------------------------------------------

struct AlatPackageSpec
{
    juce::String name;        // nama alat (mis. "Rebab")
    juce::String category;    // kategori (mis. "Alat Tambahan")
    juce::String laras;       // "Non-Laras" | "Slendro" | "Pelog"
    juce::String recorder;    // kredit perekam
    juce::String notes;       // catatan bebas
    juce::StringArray padNames;

    static constexpr int kCurrentFormatVersion = 2;

    // Tulis atribut manifest ke elemen root XML
    void writeToXml(juce::XmlElement& root) const
    {
        root.setAttribute("version", kCurrentFormatVersion);
        root.setAttribute("name",      name);
        root.setAttribute("category",  category);
        root.setAttribute("laras",     laras);
        root.setAttribute("recorder",  recorder);
        root.setAttribute("notes",     notes);
        root.setAttribute("createdAt",
                         juce::Time::getCurrentTime().toString(true, true, false, false));

        for (const auto& pad : padNames)
        {
            auto* padEl = new juce::XmlElement("Pad");
            padEl->setAttribute("name", pad);
            root.addChildElement(padEl);
        }
    }

    // Baca manifest dari XML; kembalikan false bila tidak valid
    static bool readFromXml(const juce::XmlElement& root,
                             AlatPackageSpec& out,
                             juce::String& error)
    {
        const int ver = root.getIntAttribute("version", 1);
        if (!root.hasTagName("VltAlatPackage"))
        {
            error = "Manifest bukan VltAlatPackage.";
            return false;
        }
        if (ver < 1 || ver > kCurrentFormatVersion)
        {
            error = "Versi paket (" + juce::String(ver) + ") tidak didukung. "
                    "Maks: " + juce::String(kCurrentFormatVersion) + ".";
            return false;
        }

        out.name     = root.getStringAttribute("name").trim();
        out.category = root.getStringAttribute("category", "Alat Tambahan");
        out.laras    = root.getStringAttribute("laras",    "Non-Laras");
        out.recorder = root.getStringAttribute("recorder");
        out.notes    = root.getStringAttribute("notes");

        if (out.name.isEmpty())
        {
            error = "Manifest tidak memuat nama alat.";
            return false;
        }

        for (auto* el : root.getChildIterator())
            if (el->hasTagName("Pad"))
                out.padNames.add(el->getStringAttribute("name").trim());

        return true;
    }

    // Buat spec minimal dari nama alat saja
    static AlatPackageSpec fromAlatName(const juce::String& alatName)
    {
        AlatPackageSpec spec;
        spec.name = alatName.trim();
        return spec;
    }
};
