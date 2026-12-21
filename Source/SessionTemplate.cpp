#include "SessionTemplate.h"

SamplingSession SessionTemplateIO::createEmptyTemplate(const juce::String& title)
{
    SamplingSession session;
    session.sessionTitle = title;
    SamplingSessionRow row;
    row.no = "1";
    row.instrumen = "KENDANG";
    row.laras = "Non-Laras";
    row.motifRagam = "Obyog";
    row.teknikArtikulasi = "DUNG";
    row.keterangan = "Pukulan dasar kendang";
    row.mic = "Shure SM58";
    row.player = "-";
    session.rows.push_back(row);
    return session;
}

juce::String SessionTemplateIO::mergeInto(SamplingSession& target, const SamplingSession& incoming)
{
    int added = 0, skipped = 0;
    for (const auto& row : incoming.rows)
    {
        // Baris benar-benar kosong (tanpa teknik dan tanpa deskripsi) tidak diperhitungkan.
        if (row.teknikArtikulasi.trim().isEmpty() && row.keterangan.trim().isEmpty()
            && row.wavPath.trim().isEmpty())
        {
            ++skipped;
            continue;
        }
        target.rows.push_back(row);
        target.rows.back().no = juce::String(target.rows.size());
        ++added;
    }
    return juce::String(added) + " baris ditambahkan; " + juce::String(skipped) + " baris dilewati (kosong).";
}

juce::String SessionTemplateIO::extractSharedStringText(const juce::XmlElement& siElement)
{
    juce::String result;
    for (auto* child : siElement.getChildIterator())
    {
        if (child->hasTagName("t"))
        {
            result += child->getAllSubText();
        }
        else if (child->hasTagName("r"))
        {
            if (auto* t = child->getChildByName("t"))
                result += t->getAllSubText();
        }
    }
    return result.trim();
}

int SessionTemplateIO::columnLettersToIndex(const juce::String& cellRef)
{
    int col = 0;
    for (int i = 0; i < cellRef.length(); ++i)
    {
        const auto ch = juce::CharacterFunctions::toUpperCase(cellRef[i]);
        if (ch >= 'A' && ch <= 'Z')
            col = col * 26 + (static_cast<int>(ch) - static_cast<int>('A') + 1);
        else
            break;
    }
    return col - 1; // 0-based (A=0 .. H=7, I=8)
}

bool SessionTemplateIO::loadFromXlsx(const juce::File& xlsxFile,
                                     SamplingSession& outSession,
                                     juce::String& errorOut)
{
    if (!xlsxFile.existsAsFile())
    {
        errorOut = "File Excel tidak ditemukan.";
        return false;
    }

    juce::ZipFile zip(xlsxFile);
    if (zip.getNumEntries() == 0)
    {
        errorOut = "File .xlsx tidak valid atau sedang terkunci.";
        return false;
    }

    // 1. Parse xl/sharedStrings.xml
    juce::StringArray sharedStrings;
    const int ssIndex = zip.getIndexOfFileName("xl/sharedStrings.xml", true);
    if (ssIndex >= 0)
    {
        std::unique_ptr<juce::InputStream> stream(zip.createStreamForEntry(ssIndex));
        if (stream != nullptr)
        {
            const juce::String xmlText = stream->readEntireStreamAsString();
            if (auto xml = juce::XmlDocument::parse(xmlText))
            {
                for (auto* si : xml->getChildIterator())
                {
                    if (si->hasTagName("si"))
                        sharedStrings.add(extractSharedStringText(*si));
                }
            }
        }
    }

    // 2. Parse xl/worksheets/sheet1.xml (only columns A..I to ignore stray far-right cells)
    const int sheetIndex = zip.getIndexOfFileName("xl/worksheets/sheet1.xml", true);
    if (sheetIndex < 0)
    {
        errorOut = "Sheet1 tidak ditemukan di dalam file .xlsx.";
        return false;
    }

    std::unique_ptr<juce::InputStream> sheetStream(zip.createStreamForEntry(sheetIndex));
    if (sheetStream == nullptr)
    {
        errorOut = "Gagal membaca Sheet1 dari file .xlsx.";
        return false;
    }

    auto sheetXml = juce::XmlDocument::parse(sheetStream->readEntireStreamAsString());
    if (sheetXml == nullptr)
    {
        errorOut = "XML Sheet1 tidak valid.";
        return false;
    }

    auto* sheetData = sheetXml->getChildByName("sheetData");
    if (sheetData == nullptr)
    {
        errorOut = "sheetData kosong.";
        return false;
    }

    SamplingSession parsed;
    parsed.sourceFile = xlsxFile;
    parsed.sessionTitle = xlsxFile.getFileNameWithoutExtension();

    bool headerFound = false;
    juce::String activeNo, activeInstrumen, activeLaras, activeMotif, activeMic, activePlayer;

    for (auto* rowEl : sheetData->getChildIterator())
    {
        if (!rowEl->hasTagName("row"))
            continue;

        juce::String cols[9];
        bool anyNonEmpty = false;

        for (auto* cellEl : rowEl->getChildIterator())
        {
            if (!cellEl->hasTagName("c"))
                continue;

            const int colIdx = columnLettersToIndex(cellEl->getStringAttribute("r"));
            if (colIdx < 0 || colIdx >= 9)
                continue;

            const juce::String cellType = cellEl->getStringAttribute("t");
            juce::String val;

            if (cellType == "s")
            {
                if (auto* v = cellEl->getChildByName("v"))
                {
                    const int idx = v->getAllSubText().trim().getIntValue();
                    if (idx >= 0 && idx < sharedStrings.size())
                        val = sharedStrings[idx];
                }
            }
            else if (cellType == "inlineStr")
            {
                if (auto* isEl = cellEl->getChildByName("is"))
                    val = extractSharedStringText(*isEl);
            }
            else if (auto* v = cellEl->getChildByName("v"))
            {
                val = v->getAllSubText().trim();
            }

            val = val.trim();
            if (val.isNotEmpty())
            {
                cols[colIdx] = val;
                anyNonEmpty = true;
            }
        }

        if (!anyNonEmpty)
            continue;

        const juce::String col0Upper = cols[0].toUpperCase();
        const juce::String col1Upper = cols[1].toUpperCase();

        if (!headerFound)
        {
            // Detect session title row above header (e.g. "DATA SAMPLING GAMELAN REYOG KYAI LODRA")
            if (cols[0].containsIgnoreCase("DATA SAMPLING") || cols[0].containsIgnoreCase("GAMELAN"))
                parsed.sessionTitle = cols[0];

            if (col0Upper == "NO" && (col1Upper.contains("INTRUMEN") || col1Upper.contains("INSTRUMEN")))
                headerFound = true;

            continue;
        }

        // Skip section-divider rows where only column A has an instrument heading (e.g. "GONG", "KETHUK", "BONANG")
        const bool isSectionHeading = cols[0].isNotEmpty() && !cols[0].containsOnly("0123456789")
                                   && cols[1].isEmpty() && cols[4].isEmpty() && cols[5].isEmpty();
        if (isSectionHeading)
        {
            activeInstrumen = cols[0];
            continue;
        }

        if (cols[0].isNotEmpty()) activeNo        = cols[0];
        if (cols[1].isNotEmpty()) activeInstrumen = cols[1];
        if (cols[2].isNotEmpty()) activeLaras     = cols[2];
        if (cols[3].isNotEmpty()) activeMotif     = cols[3];
        if (cols[6].isNotEmpty()) activeMic       = cols[6];
        if (cols[7].isNotEmpty()) activePlayer    = cols[7];

        // Only add meaningful sampling entries (must have at least technique/articulation or description)
        if (cols[4].isNotEmpty() || cols[5].isNotEmpty())
        {
            SamplingSessionRow row;
            row.no               = activeNo;
            row.instrumen        = activeInstrumen;
            row.laras            = activeLaras;
            row.motifRagam       = cols[3].isNotEmpty() ? cols[3] : activeMotif;
            row.teknikArtikulasi = cols[4];
            row.keterangan       = cols[5];
            row.mic              = activeMic;
            row.player           = activePlayer;
            row.wavPath          = cols[8];
            parsed.rows.push_back(std::move(row));
        }
    }

    if (parsed.rows.empty())
    {
        errorOut = "Tidak ditemukan baris data sampling (pastikan header NO | INSTRUMEN | LARAS | MOTIF/RAGAM | TEKNIK / ARTIKULASI | DESKRIPSI TEKNIK | MIKROFON | PEMAIN tersedia).";
        return false;
    }

    outSession = std::move(parsed);
    return true;
}

juce::String SessionTemplateIO::escapeCsvField(const juce::String& field)
{
    if (field.containsAnyOf(",\"\r\n"))
        return "\"" + field.replace("\"", "\"\"") + "\"";
    return field;
}

juce::StringArray SessionTemplateIO::parseCsvLine(const juce::String& line)
{
    juce::StringArray fields;
    juce::String current;
    bool inQuotes = false;

    for (int i = 0; i < line.length(); ++i)
    {
        const auto ch = line[i];
        if (inQuotes)
        {
            if (ch == '"')
            {
                if (i + 1 < line.length() && line[i + 1] == '"')
                {
                    current += '"';
                    ++i;
                }
                else
                {
                    inQuotes = false;
                }
            }
            else
            {
                current += ch;
            }
        }
        else
        {
            if (ch == '"')
            {
                inQuotes = true;
            }
            else if (ch == ',')
            {
                fields.add(current.trim());
                current.clear();
            }
            else
            {
                current += ch;
            }
        }
    }
    fields.add(current.trim());
    return fields;
}

bool SessionTemplateIO::loadFromCsv(const juce::File& csvFile,
                                    SamplingSession& outSession,
                                    juce::String& errorOut)
{
    if (!csvFile.existsAsFile())
    {
        errorOut = "File CSV tidak ditemukan.";
        return false;
    }

    juce::StringArray lines;
    csvFile.readLines(lines);

    SamplingSession parsed;
    parsed.sourceFile = csvFile;
    parsed.sessionTitle = csvFile.getFileNameWithoutExtension();

    bool headerFound = false;
    juce::String activeNo, activeInstrumen, activeLaras, activeMotif, activeMic, activePlayer;

    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.trim();
        if (line.isEmpty())
            continue;

        const auto fields = parseCsvLine(line);
        if (fields.isEmpty())
            continue;

        if (!headerFound)
        {
            if (fields[0].startsWithIgnoreCase("SESI:") || fields[0].containsIgnoreCase("DATA SAMPLING"))
                parsed.sessionTitle = fields[0].fromFirstOccurrenceOf(":", false, false).trim().isNotEmpty()
                                          ? fields[0].fromFirstOccurrenceOf(":", false, false).trim()
                                          : fields[0];

            if (fields.size() >= 2 && fields[0].equalsIgnoreCase("NO")
                && (fields[1].containsIgnoreCase("INTRUMEN") || fields[1].containsIgnoreCase("INSTRUMEN")))
            {
                headerFound = true;
            }
            continue;
        }

        auto getField = [&fields](int idx) -> juce::String
        {
            return (idx >= 0 && idx < fields.size()) ? fields[idx] : juce::String();
        };

        if (getField(0).isNotEmpty()) activeNo        = getField(0);
        if (getField(1).isNotEmpty()) activeInstrumen = getField(1);
        if (getField(2).isNotEmpty()) activeLaras     = getField(2);
        if (getField(3).isNotEmpty()) activeMotif     = getField(3);
        if (getField(6).isNotEmpty()) activeMic       = getField(6);
        if (getField(7).isNotEmpty()) activePlayer    = getField(7);

        if (getField(4).isNotEmpty() || getField(5).isNotEmpty() || getField(1).isNotEmpty())
        {
            SamplingSessionRow row;
            row.no               = activeNo;
            row.instrumen        = activeInstrumen;
            row.laras            = activeLaras;
            row.motifRagam       = getField(3).isNotEmpty() ? getField(3) : activeMotif;
            row.teknikArtikulasi = getField(4);
            row.keterangan       = getField(5);
            row.mic              = activeMic;
            row.player           = activePlayer;
            row.wavPath          = getField(8);
            parsed.rows.push_back(std::move(row));
        }
    }

    if (parsed.rows.empty())
    {
        errorOut = "CSV tidak memiliki baris data sampling.";
        return false;
    }

    outSession = std::move(parsed);
    return true;
}

bool SessionTemplateIO::saveToCsv(const juce::File& csvFile,
                                  const SamplingSession& session,
                                  juce::String& errorOut)
{
    csvFile.getParentDirectory().createDirectory();

    juce::String content;
    content << juce::String::charToString(static_cast<juce::juce_wchar>(0xFEFF)); // BOM UTF-8 untuk Excel
    content << escapeCsvField(session.sessionTitle) << "\r\n";
    content << "NO,INSTRUMEN,LARAS / TUNING,MOTIF / RAGAM,TEKNIK / ARTIKULASI,DESKRIPSI TEKNIK,MIKROFON,PEMAIN,FILE AUDIO (.WAV)\r\n";

    for (const auto& r : session.rows)
    {
        content << escapeCsvField(r.no) << ","
                << escapeCsvField(r.instrumen) << ","
                << escapeCsvField(r.laras) << ","
                << escapeCsvField(r.motifRagam) << ","
                << escapeCsvField(r.teknikArtikulasi) << ","
                << escapeCsvField(r.keterangan) << ","
                << escapeCsvField(r.mic) << ","
                << escapeCsvField(r.player) << ","
                << escapeCsvField(r.wavPath) << "\r\n";
    }

    if (!csvFile.replaceWithText(content))
    {
        errorOut = "Gagal menyimpan file CSV ke " + csvFile.getFullPathName();
        return false;
    }

    return true;
}

bool SessionTemplateIO::saveToXlsx(const juce::File& xlsxFile,
                                   const SamplingSession& session,
                                   juce::String& errorOut)
{
    auto esc = [](const juce::String& t)
    {
        return t.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("\"", "&quot;");
    };
    auto cell = [&esc](int col, int row, const juce::String& text)
    {
        return "<c r=\"" + juce::String::charToString(static_cast<juce::juce_wchar>('A' + col)) + juce::String(row)
             + "\" t=\"inlineStr\"><is><t xml:space=\"preserve\">" + esc(text) + "</t></is></c>";
    };

    juce::String sheet = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
        "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\"><sheetData>";
    sheet << "<row r=\"1\">" << cell(0, 1, session.sessionTitle) << "</row>";

    static const char* headers[9] = { "NO", "INSTRUMEN", "LARAS / TUNING", "MOTIF / RAGAM", "TEKNIK / ARTIKULASI",
                                      "DESKRIPSI TEKNIK", "MIKROFON", "PEMAIN", "FILE AUDIO (.WAV)" };
    sheet << "<row r=\"2\">";
    for (int c = 0; c < 9; ++c)
        sheet << cell(c, 2, headers[c]);
    sheet << "</row>";

    int rowNo = 3;
    for (const auto& r : session.rows)
    {
        const juce::String vals[9] = { r.no, r.instrumen, r.laras, r.motifRagam, r.teknikArtikulasi,
                                       r.keterangan, r.mic, r.player, r.wavPath };
        sheet << "<row r=\"" << rowNo << "\">";
        for (int c = 0; c < 9; ++c)
            if (vals[c].isNotEmpty())
                sheet << cell(c, rowNo, vals[c]);
        sheet << "</row>";
        ++rowNo;
    }
    sheet << "</sheetData></worksheet>";

    const juce::String head = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>";
    const juce::String contentTypes = head +
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
        "<Override PartName=\"/xl/worksheets/sheet1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
        "</Types>";
    const juce::String rootRels = head +
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"xl/workbook.xml\"/>"
        "</Relationships>";
    const juce::String workbook = head +
        "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
        "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">"
        "<sheets><sheet name=\"Sesi Sampling\" sheetId=\"1\" r:id=\"rId1\"/></sheets></workbook>";
    const juce::String workbookRels = head +
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" Target=\"worksheets/sheet1.xml\"/>"
        "</Relationships>";

    juce::ZipFile::Builder builder;
    auto add = [&builder](const juce::String& path, const juce::String& text)
    {
        builder.addEntry(new juce::MemoryInputStream(text.toRawUTF8(), text.getNumBytesAsUTF8(), true),
                         9, path, juce::Time::getCurrentTime());
    };
    add("[Content_Types].xml", contentTypes);
    add("_rels/.rels", rootRels);
    add("xl/workbook.xml", workbook);
    add("xl/_rels/workbook.xml.rels", workbookRels);
    add("xl/worksheets/sheet1.xml", sheet);

    xlsxFile.getParentDirectory().createDirectory();
    juce::TemporaryFile tmp(xlsxFile);
    {
        juce::FileOutputStream out(tmp.getFile());
        if (!out.openedOk() || !builder.writeToStream(out, nullptr))
        {
            errorOut = "Gagal menulis file Excel ke " + xlsxFile.getFullPathName();
            return false;
        }
    }
    if (!tmp.overwriteTargetFileWithTemporary())
    {
        errorOut = "Gagal menyimpan file Excel ke " + xlsxFile.getFullPathName();
        return false;
    }
    return true;
}

int SessionTemplateIO::normalizeProfessionalLanguage(SamplingSession& session)
{
    int changes = 0;

    auto replaceWholeWordIgnoreCase = [](juce::String text, const juce::String& word, const juce::String& replacement) -> juce::String
    {
        const int wordLen = word.length();
        if (wordLen == 0)
            return text;

        auto isWordChar = [](juce::juce_wchar ch)
        {
            return juce::CharacterFunctions::isLetterOrDigit(ch) || ch == '_';
        };

        int searchFrom = 0;
        while (searchFrom < text.length())
        {
            const int idx = text.indexOfIgnoreCase(searchFrom, word);
            if (idx < 0)
                break;

            const bool leftOk  = (idx == 0) || !isWordChar(text[idx - 1]);
            const int endIdx   = idx + wordLen;
            const bool rightOk = (endIdx >= text.length()) || !isWordChar(text[endIdx]);

            if (leftOk && rightOk)
            {
                text = text.substring(0, idx) + replacement + text.substring(endIdx);
                searchFrom = idx + replacement.length();
            }
            else
            {
                searchFrom = idx + 1;
            }
        }
        return text;
    };

    auto cleanPunctuationAndSpaces = [](juce::String cleaned) -> juce::String
    {
        cleaned = cleaned.trim();
        while (cleaned.contains("  "))
            cleaned = cleaned.replace("  ", " ");

        // Hapus spasi sebelum tanda baca penutup dan tambahkan spasi setelah kurung tutup sebelum huruf/angka
        cleaned = cleaned.replace(" ,", ",")
                         .replace(" .", ".")
                         .replace(" ;", ";")
                         .replace(" :", ":")
                         .replace(" )", ")")
                         .replace("( ", "(");

        juce::String spaced;
        spaced.preallocateBytes(static_cast<size_t>(cleaned.getNumBytesAsUTF8()) + 16);
        for (int i = 0; i < cleaned.length(); ++i)
        {
            const auto ch = cleaned[i];
            spaced += ch;
            if ((ch == ')' || ch == ',' || ch == ';') && i + 1 < cleaned.length())
            {
                const auto next = cleaned[i + 1];
                const bool decimalComma = (ch == ',') && i > 0
                                       && juce::CharacterFunctions::isDigit(cleaned[i - 1])
                                       && juce::CharacterFunctions::isDigit(next);
                if (!decimalComma && juce::CharacterFunctions::isLetterOrDigit(next))
                    spaced += ' ';
            }
        }
        while (spaced.contains("  "))
            spaced = spaced.replace("  ", " ");
        return spaced.trim();
    };

    auto capitalizeFirstLetter = [](juce::String s) -> juce::String
    {
        for (int i = 0; i < s.length(); ++i)
        {
            if (juce::CharacterFunctions::isLetter(s[i]))
            {
                const auto upper = juce::CharacterFunctions::toUpperCase(s[i]);
                if (upper != s[i])
                    s = s.substring(0, i) + juce::String::charToString(upper) + s.substring(i + 1);
                break;
            }
        }
        return s;
    };

    auto cleanBase = [&](juce::String& s)
    {
        const juce::String cleaned = cleanPunctuationAndSpaces(s);
        if (cleaned != s)
        {
            s = cleaned;
            ++changes;
        }
    };

    auto cleanInstrument = [&](juce::String& s)
    {
        juce::String cleaned = cleanPunctuationAndSpaces(s);
        const juce::String low = cleaned.toLowerCase();
        // Normalisasi variasi ejaan yang jelas tanpa melebur sub-instrumen arsip (KEMPUL, KETHUK tetap terjaga)
        if (low == "kendhang" || low == "kendang")       cleaned = "KENDANG";
        else if (low == "ketipung")                      cleaned = "KETIPUNG";
        else if (low == "slompret" || low == "selompret") cleaned = "SLOMPRET";
        else if (low == "angklung")                      cleaned = "ANGKLUNG";
        else if (low == "bonang")                        cleaned = "BONANG";
        else if (low == "gong")                          cleaned = "GONG";
        else if (low == "kenong")                        cleaned = "KENONG";
        else if (low == "kempul")                        cleaned = "KEMPUL";
        else if (low == "kethuk" || low == "ketuk")      cleaned = "KETHUK";
        else if (low == "senggak")                       cleaned = "SENGGAK";
        else if (low == "demo")                          cleaned = "DEMO";

        if (cleaned != s)
        {
            s = cleaned;
            ++changes;
        }
    };

    auto cleanLaras = [&](juce::String& s)
    {
        juce::String cleaned = cleanPunctuationAndSpaces(s);
        const juce::String low = cleaned.toLowerCase();
        // Pertahankan catatan tuning arsip seperti "t = B" atau "Slendro / Pelog"
        if (low == "slendro")                                        cleaned = "Slendro";
        else if (low == "pelog")                                     cleaned = "Pelog";
        else if (low == "non laras" || low == "non-laras" || low == "nonlaras") cleaned = "Non-Laras";
        else if (low == "slendro / pelog" || low == "slendro/pelog") cleaned = "Slendro / Pelog";

        if (cleaned != s)
        {
            s = cleaned;
            ++changes;
        }
    };

    auto cleanMotif = [&](juce::String& s)
    {
        juce::String cleaned = cleanPunctuationAndSpaces(s);
        cleaned = replaceWholeWordIgnoreCase(cleaned, "obyog", "Obyog");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "ponoragan", "Ponoragan");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "umum", "Umum");
        if (cleaned != s)
        {
            s = cleaned;
            ++changes;
        }
    };

    auto cleanAudioAndDesc = [&](juce::String& s, bool capitalizeSentence)
    {
        juce::String cleaned = cleanPunctuationAndSpaces(s);
        cleaned = cleaned.replace("SM 58", "SM58", true)
                         .replace("SM 57", "SM57", true);

        cleaned = replaceWholeWordIgnoreCase(cleaned, "dinamic", "Dynamic");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "dynamic", "Dynamic");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "condenser", "Condenser");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "kondenser", "Condenser");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "kondensor", "Condenser");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "ribbon", "Ribbon");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "shure", "Shure");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "milisecond", "ms");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "millisecond", "ms");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "milidetik", "ms");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "khz", "kHz");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "hz", "Hz");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "db", "dB");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "pithet", "pitet");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "obyog", "Obyog");
        cleaned = replaceWholeWordIgnoreCase(cleaned, "ponoragan", "Ponoragan");

        if (capitalizeSentence)
            cleaned = capitalizeFirstLetter(cleaned);

        if (cleaned != s)
        {
            s = cleaned;
            ++changes;
        }
    };

    cleanBase(session.sessionTitle);
    for (auto& r : session.rows)
    {
        cleanBase(r.no);
        cleanInstrument(r.instrumen);
        cleanLaras(r.laras);
        cleanMotif(r.motifRagam);
        cleanBase(r.teknikArtikulasi);
        cleanAudioAndDesc(r.keterangan, true);
        cleanAudioAndDesc(r.mic, false);
        cleanBase(r.player);
    }

    return changes;
}

juce::String SessionTemplateIO::buildQualityAdvice(const SamplingSession& session, bool& isCompleteOut)
{
    if (session.rows.empty())
    {
        isCompleteOut = false;
        return "Saran: Sesi masih kosong. Klik '+ Baris' atau 'Impor Excel' untuk memulai.";
    }

    int missingWav = 0;
    int missingDesc = 0;
    int missingMeta = 0;

    for (const auto& r : session.rows)
    {
        if (r.wavPath.trim().isEmpty())
            ++missingWav;
        if (r.keterangan.trim().isEmpty())
            ++missingDesc;
        if (r.mic.trim().isEmpty() || r.player.trim().isEmpty() || r.player.trim() == "-")
            ++missingMeta;
    }

    juce::StringArray tips;
    if (missingWav > 0)
        tips.add(juce::String(missingWav) + " baris belum ditautkan berkas audio");
    if (missingDesc > 0)
        tips.add(juce::String(missingDesc) + " baris belum memiliki Deskripsi Teknik");
    if (missingMeta > 0)
        tips.add(juce::String(missingMeta) + " baris belum lengkap Mikrofon/Pemain");

    if (tips.isEmpty())
    {
        isCompleteOut = true;
        return "Status Sesi: Lengkap dan siap arsip (" + juce::String(session.rows.size())
             + " baris siap digunakan dan didistribusikan).";
    }

    isCompleteOut = false;
    return "Saran Kelengkapan: " + tips.joinIntoString("  |  ");
}
