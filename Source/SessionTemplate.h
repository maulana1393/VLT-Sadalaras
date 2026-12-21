#pragma once

#include <juce_core/juce_core.h>
#include <vector>

struct SamplingSessionRow
{
    juce::String no;
    juce::String instrumen;
    juce::String laras;
    juce::String motifRagam;
    juce::String teknikArtikulasi;
    juce::String keterangan;
    juce::String mic;
    juce::String player;
    juce::String wavPath; // Optional linked .wav file for this technique/articulation
};

struct SamplingSession
{
    juce::String sessionTitle { "DATA SAMPLING SESI BARU" };
    juce::File sourceFile;
    std::vector<SamplingSessionRow> rows;
};

class SessionTemplateIO
{
public:
    static bool loadFromXlsx(const juce::File& xlsxFile, SamplingSession& outSession, juce::String& errorOut);
    static bool loadFromCsv(const juce::File& csvFile, SamplingSession& outSession, juce::String& errorOut);
    static bool saveToCsv(const juce::File& csvFile, const SamplingSession& session, juce::String& errorOut);
    static bool saveToXlsx(const juce::File& xlsxFile, const SamplingSession& session, juce::String& errorOut);
    static SamplingSession createEmptyTemplate(const juce::String& title = "DATA SAMPLING SESI BARU");
    static int normalizeProfessionalLanguage(SamplingSession& session);
    static juce::String buildQualityAdvice(const SamplingSession& session, bool& isCompleteOut);

    // Gabungkan baris sesi lain ke sesi aktif tanpa menghapus baris yang sudah ada.
    // Ringkasan: "N baris ditambahkan; M dilewati (kosong)." Kesalahan parsing dilempar ke errorOut.
    static juce::String mergeInto(SamplingSession& target, const SamplingSession& incoming);

private:
    static juce::String extractSharedStringText(const juce::XmlElement& siElement);
    static int columnLettersToIndex(const juce::String& cellRef);
    static juce::String escapeCsvField(const juce::String& field);
    static juce::StringArray parseCsvLine(const juce::String& line);
};
