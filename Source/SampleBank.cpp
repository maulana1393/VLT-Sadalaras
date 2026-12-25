#include "SampleBank.h"
#include "PianoKeyboardGeometry.h"
#include <algorithm>

SampleBankLoader::SampleBankLoader()
{
    formatManager.registerBasicFormats();
}

VelocityLayer SampleBankLoader::detectVelocityLayer(const juce::String& stem)
{
    const auto tokens = juce::StringArray::fromTokens(stem.toLowerCase(), "_- ", "");
    for (const auto& t : tokens)
    {
        if (t == "soft" || t == "pelan" || t == "pp" || t == "p" || t == "low")
            return VelocityLayer::Soft;
        if (t == "med" || t == "medium" || t == "sedang" || t == "mf" || t == "mid")
            return VelocityLayer::Medium;
        if (t == "hard" || t == "keras" || t == "ff" || t == "f" || t == "high")
            return VelocityLayer::Hard;
    }
    return VelocityLayer::Any;
}

double SampleBankLoader::detectTempoBpmFromFileName(const juce::String& fileNameOrStem)
{
    const juce::String lower = fileNameOrStem.toLowerCase();

    // Cari kemunculan terakhir "bpm", lalu baca angka di depannya (mis. "_120bpm", "-90 BPM").
    int searchEnd = lower.length();
    while (searchEnd > 0)
    {
        const int pos = lower.substring(0, searchEnd).lastIndexOfIgnoreCase("bpm");
        if (pos <= 0)
            break;

        int i = pos - 1;
        while (i >= 0 && (lower[i] == ' ' || lower[i] == '_' || lower[i] == '-'))
            --i;

        const int numEnd = i + 1;
        while (i >= 0 && (juce::CharacterFunctions::isDigit(lower[i]) || lower[i] == '.'))
            --i;
        const int numStart = i + 1;

        if (numEnd > numStart)
        {
            const double value = lower.substring(numStart, numEnd).getDoubleValue();
            if (value >= 20.0 && value <= 300.0)
                return value;
        }
        searchEnd = pos;
    }
    return 0.0;
}

juce::String SampleBankLoader::stripVariationSuffix(const juce::String& stem)
{
    juce::String result = stem;

    for (int pass = 0; pass < 2; ++pass)
    {
        const auto lower = result.toLowerCase();
        const int lastSep = juce::jmax(lower.lastIndexOfChar('_'), lower.lastIndexOfChar('-'));
        if (lastSep <= 0)
            break;

        const auto suffix = lower.substring(lastSep + 1);
        const bool isVarTag = (suffix.startsWith("v") && suffix.substring(1).containsOnly("0123456789") && suffix.length() > 1)
                           || (suffix.startsWith("rr") && suffix.substring(2).containsOnly("0123456789") && suffix.length() > 2);
        const bool isBpmTag = suffix.endsWith("bpm") && suffix.length() > 3
                           && suffix.substring(0, suffix.length() - 3).containsOnly("0123456789.");
        const bool isVelTag = (suffix == "soft" || suffix == "pelan" || suffix == "pp" || suffix == "p" || suffix == "low"
                            || suffix == "med" || suffix == "medium" || suffix == "sedang" || suffix == "mf" || suffix == "mid"
                            || suffix == "hard" || suffix == "keras" || suffix == "ff" || suffix == "f" || suffix == "high");

        if (isVarTag || isVelTag || isBpmTag)
            result = result.substring(0, lastSep);
        else
            break;
    }

    return result;
}

bool SampleBankLoader::isSupportedAudioFile(const juce::File& file)
{
    return file.existsAsFile()
        && (file.hasFileExtension("wav")
            || file.hasFileExtension("aif")
            || file.hasFileExtension("aiff")
            || file.hasFileExtension("flac"));
}

juce::String SampleBankLoader::getAudioWildcard()
{
    return "*.wav;*.aif;*.aiff;*.flac";
}

juce::String SampleBankLoader::customMidiKeyId(int midiNote)
{
    return "midi_" + juce::String(midiNote);
}

int SampleBankLoader::midiNoteFromCustomKeyId(const juce::String& keyId) noexcept
{
    if (!keyId.startsWithIgnoreCase("midi_"))
        return -1;
    const auto value = keyId.fromFirstOccurrenceOf("_", false, false);
    if (value.isEmpty() || !value.containsOnly("0123456789"))
        return -1;
    const int note = value.getIntValue();
    return PianoKeyboardGeometry::isValidNote(note) ? note : -1;
}

std::shared_ptr<SampleVariation> SampleBankLoader::loadWavFile(const juce::File& file, int sessionRowIndex)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return nullptr;

    auto variation = std::make_shared<SampleVariation>();
    variation->fileName = file.getFileName();
    variation->sourceFile = file;
    variation->sessionRowIndex = sessionRowIndex;
    variation->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    variation->velocityLayer = detectVelocityLayer(file.getFileNameWithoutExtension());
    variation->detectedBpm = detectTempoBpmFromFileName(file.getFileNameWithoutExtension());

    const int numChannels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));
    const int numSamples = static_cast<int>(juce::jmin<juce::int64>(reader->lengthInSamples, 44100 * 30));

    variation->buffer.setSize(numChannels, numSamples);
    reader->read(&variation->buffer, 0, numSamples, 0, true, numChannels > 1);
    return variation;
}

std::shared_ptr<LoadedInstrumentBank> SampleBankLoader::loadBank(const juce::File& libraryRoot,
                                                                 InstrumentId instrument,
                                                                 Laras laras,
                                                                 const SamplingSession* session,
                                                                 const juce::StringArray* padOrder,
                                                         const juce::String* alatFilter,
                                                         const juce::StringArray* hiddenPaths)
{
    auto bank = std::make_shared<LoadedInstrumentBank>();
    bank->instrument = instrument;
    bank->laras = laras;

    const auto& info = InstrumentModel::getInfo(instrument);
    const juce::String larasDirName = (laras == Laras::Slendro) ? "slendro" : "pelog";

    // "Lainnya": bila satu alat tambahan dipilih, hanya baris alat itu yang dimuat.
    const juce::String alat = (instrument == InstrumentId::Lainnya && alatFilter != nullptr) ? alatFilter->trim() : juce::String();
    auto rowMatchesInstrument = [instrument, alat](const SamplingSessionRow& r)
    {
        if (!InstrumentModel::sessionNameMatchesInstrument(instrument, r.instrumen))
            return false;
        return alat.isEmpty() || r.instrumen.trim().equalsIgnoreCase(alat);
    };

    std::map<juce::String, juce::File> wavNameIndex;
    bool wavIndexBuilt = false;
    auto wavFor = [&](const SamplingSessionRow& r)
    {
        return resolveWavPath(r.wavPath, libraryRoot, session, wavNameIndex, wavIndexBuilt);
    };

    // Berkas folder Samples yang dihapus pengguna dari dalam aplikasi tidak dimuat lagi.
    auto isHidden = [hiddenPaths](const juce::File& f)
    {
        if (hiddenPaths == nullptr || hiddenPaths->isEmpty())
            return false;
        return hiddenPaths->contains(f.getFullPathName());
    };

    juce::File samplesDir = libraryRoot.getChildFile("Samples")
                                       .getChildFile(larasDirName)
                                       .getChildFile(info.folderName);

    const juce::String audioWildcard = getAudioWildcard();
    auto hasAnyWavRecursive = [&audioWildcard](const juce::File& dir)
    {
        return dir.isDirectory()
            && !dir.findChildFiles(juce::File::findFiles, true, audioWildcard).isEmpty();
    };

    if (!hasAnyWavRecursive(samplesDir))
    {
        juce::File commonDir = libraryRoot.getChildFile("Samples")
                                          .getChildFile("common")
                                          .getChildFile(info.folderName);
        if (hasAnyWavRecursive(commonDir))
            samplesDir = commonDir;
        else if (instrument == InstrumentId::Kethuk)
        {
            // Backward compatibility for earlier "kethuk" folders
            juce::File legacyLaras = libraryRoot.getChildFile("Samples").getChildFile(larasDirName).getChildFile("kethuk");
            juce::File legacyCommon = libraryRoot.getChildFile("Samples").getChildFile("common").getChildFile("kethuk");
            if (hasAnyWavRecursive(legacyLaras))
                samplesDir = legacyLaras;
            else if (hasAnyWavRecursive(legacyCommon))
                samplesDir = legacyCommon;
        }
    }

    if (info.usesLarasScale)
    {
        const auto larasSlots = InstrumentModel::getLarasSlots(laras);
        for (const auto& s : larasSlots)
        {
            SampleSlot slot;
            slot.midiNote = s.midiNote;
            slot.keyId = s.keyId;
            slot.label = s.label;
            slot.octave = s.octave;
            bank->midiToSlotIndex[slot.midiNote] = bank->slots.size();
            bank->slots.push_back(std::move(slot));
        }

        // 1. Load per-note variation folders first (e.g. Samples/slendro/slompret/1_1/*.wav).
        for (auto& slot : bank->slots)
        {
            juce::File noteDir = samplesDir.getChildFile(slot.keyId);
            if (!noteDir.isDirectory())
                continue;

            juce::Array<juce::File> noteWavs;
            noteDir.findChildFiles(noteWavs, juce::File::findFiles, false, audioWildcard);
            noteWavs.sort();

            for (const auto& file : noteWavs)
            {
                if (isHidden(file))
                    continue;
                if (auto var = loadWavFile(file))
                {
                    slot.variations.push_back(std::move(var));
                    bank->totalAudioFiles++;
                }
                else
                {
                    bank->failedAudioFiles++;
                    bank->lastErrorMessage = "Gagal membaca: " + file.getFileName();
                }
            }
        }

        // 2. Also load flat WAV files in samplesDir matching keyId (e.g. 1_1_v1.wav, 1_1_v2.wav).
        juce::Array<juce::File> topLevelWavs;
        if (samplesDir.isDirectory())
        {
            samplesDir.findChildFiles(topLevelWavs, juce::File::findFiles, false, audioWildcard);
            topLevelWavs.sort();
        }

        std::vector<juce::File> unmatched;
        for (const auto& file : topLevelWavs)
        {
            const juce::String baseKey = stripVariationSuffix(file.getFileNameWithoutExtension());
            bool matched = false;

            for (auto& slot : bank->slots)
            {
                if (baseKey.equalsIgnoreCase(slot.keyId)
                    || baseKey.startsWithIgnoreCase(slot.keyId + "_"))
                {
                    if (isHidden(file))
                        break;
                    if (auto var = loadWavFile(file))
                    {
                        slot.variations.push_back(std::move(var));
                        bank->totalAudioFiles++;
                        matched = true;
                    }
                    break;
                }
            }

            if (!matched)
                unmatched.push_back(file);
        }

        size_t fallbackIdx = 0;
        for (const auto& file : unmatched)
        {
            if (isHidden(file))
                continue;
            while (fallbackIdx < bank->slots.size() && !bank->slots[fallbackIdx].variations.empty())
                ++fallbackIdx;

            if (fallbackIdx >= bank->slots.size())
                break;

            if (auto var = loadWavFile(file))
            {
                bank->slots[fallbackIdx].variations.push_back(std::move(var));
                bank->totalAudioFiles++;
                ++fallbackIdx;
            }
        }

        // 3. Also load any audio files linked via Sesi Excel matching melodic keyId or technique name
        if (session != nullptr)
        {
            for (size_t rowIdx = 0; rowIdx < session->rows.size(); ++rowIdx)
            {
                const auto& row = session->rows[rowIdx];
                if (!rowMatchesInstrument(row))
                    continue;

                const juce::String rowKey = row.teknikArtikulasi.trim();
                if (rowKey.isEmpty())
                    continue;

                SampleSlot* target = nullptr;
                const int customMidi = midiNoteFromCustomKeyId(rowKey);
                if (customMidi >= 0)
                {
                    const auto existing = bank->midiToSlotIndex.find(customMidi);
                    if (existing != bank->midiToSlotIndex.end())
                        target = &bank->slots[existing->second];
                    else
                    {
                        SampleSlot custom;
                        custom.midiNote = customMidi;
                        custom.keyId = rowKey;
                        custom.label = juce::MidiMessage::getMidiNoteName(customMidi, true, true, 3);
                        custom.octave = 0;
                        bank->midiToSlotIndex[customMidi] = bank->slots.size();
                        bank->slots.push_back(std::move(custom));
                        target = &bank->slots.back();
                    }
                }
                for (auto& slot : bank->slots)
                {
                    if (rowKey.equalsIgnoreCase(slot.keyId)
                        || rowKey.startsWithIgnoreCase(slot.keyId + "_")
                        || rowKey.equalsIgnoreCase(slot.label))
                    {
                        target = &slot;
                        break;
                    }
                }

                // Teknik yang bukan nomor nada (mis. "Gedruk", "Tiup Panjang") dibuatkan pad sendiri.
                if (target == nullptr)
                {
                    const juce::String key = rowKey.toLowerCase().replaceCharacter(' ', '_');
                    for (auto& slot : bank->slots)
                        if (slot.octave == 0 && slot.keyId == key)
                            target = &slot;

                    if (target == nullptr && bank->slots.size() - larasSlots.size() < 40)
                    {
                        SampleSlot extra;
                        extra.midiNote = 48 + 36 + 1 + static_cast<int>(bank->slots.size()) - static_cast<int>(larasSlots.size());
                        extra.keyId = key;
                        extra.label = rowKey;
                        extra.octave = 0;
                        bank->midiToSlotIndex[extra.midiNote] = bank->slots.size();
                        bank->slots.push_back(std::move(extra));
                        target = &bank->slots.back();
                    }
                }

                const juce::File wavFile = wavFor(row);
                if (target != nullptr && wavFile.existsAsFile())
                {
                    if (auto var = loadWavFile(wavFile, static_cast<int>(rowIdx)))
                    {
                        target->variations.push_back(std::move(var));
                        bank->totalAudioFiles++;
                    }
                    else
                    {
                        bank->failedAudioFiles++;
                        bank->lastErrorMessage = "Gagal membaca: " + wavFile.getFileName();
                    }
                }
                else if (target != nullptr && row.wavPath.trim().isNotEmpty())
                {
                    bank->failedAudioFiles++;
                    bank->lastErrorMessage = "Berkas tidak ditemukan: " + row.wavPath.trim();
                }
            }
        }
    }
    else
    {
        std::map<juce::String, size_t> stemToSlot;

        auto getOrCreateSlot = [&](const juce::String& key, const juce::String& displayLabel) -> SampleSlot&
        {
            auto it = stemToSlot.find(key);
            if (it != stemToSlot.end())
                return bank->slots[it->second];

            SampleSlot slot;
            // Kunci "midi_<n>" (input tuts piano 88) menempel pada nada yang dituju.
            const int customMidi = midiNoteFromCustomKeyId(key);
            if (customMidi >= 0)
                slot.midiNote = customMidi;
            else
            {
                // Pad teknik biasa: rentang luas mulai C2 (36) supaya tidak menumpuk
                // di C3-F3 dan semua 88 tuts bisa dipakai untuk sampling.
                slot.midiNote = 36 + static_cast<int>(bank->slots.size());
                if (!PianoKeyboardGeometry::isValidNote(slot.midiNote))
                    slot.midiNote = 48 + static_cast<int>(bank->slots.size());
            }
            slot.keyId = key;
            slot.label = displayLabel;
            slot.octave = 1;

            const size_t idx = bank->slots.size();
            stemToSlot[key] = idx;
            bank->midiToSlotIndex[slot.midiNote] = idx;
            bank->slots.push_back(std::move(slot));
            return bank->slots[idx];
        };

        // 1. Load per-articulation variation folders (e.g. Samples/common/kendang/dung/*.wav).
        if (samplesDir.isDirectory())
        {
            juce::Array<juce::File> subDirs;
            samplesDir.findChildFiles(subDirs, juce::File::findDirectories, false);
            subDirs.sort();

            for (const auto& subDir : subDirs)
            {
                const juce::String folderName = subDir.getFileName();
                const juce::String key = folderName.toLowerCase();
                const juce::String label = folderName.replaceCharacter('_', ' ');
                auto& slot = getOrCreateSlot(key, label);

                juce::Array<juce::File> subWavs;
                subDir.findChildFiles(subWavs, juce::File::findFiles, false, audioWildcard);
                subWavs.sort();

                for (const auto& file : subWavs)
                {
                    if (isHidden(file))
                        continue;
                    if (auto var = loadWavFile(file))
                    {
                        slot.variations.push_back(std::move(var));
                        bank->totalAudioFiles++;
                    }
                    else
                    {
                        bank->failedAudioFiles++;
                        bank->lastErrorMessage = "Gagal membaca: " + file.getFileName();
                    }
                }
            }

            // 2. Also load flat audio files grouped by stem (e.g. dung_v1.wav, dung_v2.flac).
            juce::Array<juce::File> topWavs;
            samplesDir.findChildFiles(topWavs, juce::File::findFiles, false, audioWildcard);
            topWavs.sort();

            for (const auto& file : topWavs)
            {
                const juce::String stem = stripVariationSuffix(file.getFileNameWithoutExtension());
                const juce::String key = stem.toLowerCase();
                if (isHidden(file))
                    continue;
                if (auto var = loadWavFile(file))
                {
                    auto& slot = getOrCreateSlot(key, stem.replaceCharacter('_', ' '));
                    slot.variations.push_back(std::move(var));
                    bank->totalAudioFiles++;
                }
            }
        }

        // 3. Merge rows from Sesi Excel (automatically adds new pads for every Teknik/Artikulasi
        //    and loads any linked audio files into that pad's variation list!)
        if (session != nullptr)
        {
            for (size_t rowIdx = 0; rowIdx < session->rows.size(); ++rowIdx)
            {
                const auto& row = session->rows[rowIdx];
                if (!rowMatchesInstrument(row))
                    continue;

                juce::String label = row.teknikArtikulasi.trim();
                if (label.isEmpty())
                    continue;
                if (instrument == InstrumentId::Lainnya && alat.isEmpty())   // beda alat, beda pad
                    label = row.instrumen.trim() + " - " + label;

                const juce::String key = label.toLowerCase().replaceCharacter(' ', '_');
                auto& slot = getOrCreateSlot(key, label);

                if (row.wavPath.trim().isNotEmpty())
                {
                    const juce::File wavFile = wavFor(row);
                    if (wavFile.existsAsFile())
                    {
                        if (auto var = loadWavFile(wavFile, static_cast<int>(rowIdx)))
                        {
                            slot.variations.push_back(std::move(var));
                            bank->totalAudioFiles++;
                        }
                        else
                        {
                            bank->failedAudioFiles++;
                            bank->lastErrorMessage = "Gagal membaca: " + wavFile.getFileName();
                        }
                    }
                    else
                    {
                        bank->failedAudioFiles++;
                        bank->lastErrorMessage = "Berkas tidak ditemukan: " + row.wavPath.trim();
                    }
                }
            }
        }

        if (bank->slots.empty())
        {
            juce::StringArray defaults;
            switch (instrument)
            {
                case InstrumentId::Kendang:  defaults = { "Dung", "Tak", "Dang", "Tong", "Ket", "Dlang" }; break;
                case InstrumentId::Ketipung: defaults = { "Dung", "Tak", "Tong", "Plak" }; break;
                case InstrumentId::Gong:     defaults = { "Gong Ageng", "Gong Suwukan", "Kempul" }; break;
                case InstrumentId::Kethuk:   defaults = { "Kenong 1", "Kenong 2", "Kethuk" }; break;
                case InstrumentId::Senggak:  defaults = { "Senggak 1", "Senggak 2", "Senggak 3", "Senggak 4" }; break;
                default: break;
            }

            for (int i = 0; i < defaults.size(); ++i)
            {
                SampleSlot slot;
                slot.midiNote = 48 + i;
                slot.keyId = defaults[i].toLowerCase().replaceCharacter(' ', '_');
                slot.label = defaults[i];
                bank->midiToSlotIndex[slot.midiNote] = bank->slots.size();
                bank->slots.push_back(std::move(slot));
            }
        }

    }

    // Default sinkron tempo per pad: BPM asli dibaca dari tag nama berkas, mode ulur
    // mengikuti jenis instrumen (melodis laras -> Jaga Nada, ritmis -> Varispeed).
    for (auto& slot : bank->slots)
    {
        double detected = 0.0;
        for (const auto& var : slot.variations)
        {
            if (var != nullptr && var->detectedBpm > 0.0)
            {
                detected = var->detectedBpm;
                break;
            }
        }
        slot.sourceBpm = detected;
        slot.stretchMode = info.usesLarasScale ? TempoStretchMode::JagaNada : TempoStretchMode::Varispeed;
        slot.sourceBpmOverridden = false;
        slot.stretchModeOverridden = false;
    }

    // Urutan pad buatan pengguna (digeser di papan pad / tampilan tuts).
    // - Instrumen non-melodis: nomor MIDI mengikuti posisi pad (48 + indeks).
    // - Instrumen melodis (laras): nomor MIDI tetap menempel pada nada, hanya urutan tampilannya yang bergeser.
    if (padOrder != nullptr && !padOrder->isEmpty() && bank->slots.size() > 1)
    {
        std::vector<SampleSlot> sorted;
        sorted.reserve(bank->slots.size());
        std::vector<bool> taken(bank->slots.size(), false);

        for (const auto& key : *padOrder)
        {
            for (size_t i = 0; i < bank->slots.size(); ++i)
            {
                if (!taken[i] && bank->slots[i].keyId == key)
                {
                    taken[i] = true;
                    sorted.push_back(std::move(bank->slots[i]));
                    break;
                }
            }
        }
        for (size_t i = 0; i < bank->slots.size(); ++i)
            if (!taken[i])
                sorted.push_back(std::move(bank->slots[i]));

        bank->slots = std::move(sorted);
        bank->midiToSlotIndex.clear();
        for (size_t i = 0; i < bank->slots.size(); ++i)
        {
            // Kunci "midi_<n>" (input tuts piano) menempel pada nadanya; reorder
            // hanya mengubah urutan tampilan, bukan nomor MIDI-nya.
            if (!info.usesLarasScale && midiNoteFromCustomKeyId(bank->slots[i].keyId) < 0)
                bank->slots[i].midiNote = 48 + static_cast<int>(i);
            bank->midiToSlotIndex[bank->slots[i].midiNote] = i;
        }
    }

    return bank;
}

juce::File SampleBankLoader::resolveWavPath(const juce::String& rawPath,
                                            const juce::File& libraryRoot,
                                            const SamplingSession* session,
                                            std::map<juce::String, juce::File>& nameIndex,
                                            bool& indexBuilt)
{
    // String::unquoted() would swallow backslashes, so strip the quotes by hand.
    juce::String path = rawPath.replaceCharacter('\\', '/').trim()
                               .trimCharactersAtStart("\"'").trimCharactersAtEnd("\"'").trim();
    if (path.isEmpty())
        return {};

    if (path.startsWith("~/"))
        path = juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFullPathName() + path.substring(1);

    auto existing = [](const juce::File& f) { return f.existsAsFile() ? f : juce::File(); };

    if (juce::File::isAbsolutePath(path))
    {
        if (auto f = existing(juce::File(path)); f != juce::File())
            return f;
    }
    else
    {
        const juce::File docs = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("VLT Sadalaras");
        std::vector<juce::File> bases;
        if (session != nullptr && session->sourceFile != juce::File())
            bases.push_back(session->sourceFile.getParentDirectory());
        bases.push_back(libraryRoot);
        bases.push_back(libraryRoot.getChildFile("Sessions"));
        bases.push_back(libraryRoot.getChildFile("Samples"));
        bases.push_back(libraryRoot.getChildFile("Recordings"));
        bases.push_back(docs);
        bases.push_back(docs.getChildFile("Sessions"));
        bases.push_back(docs.getChildFile("Samples"));
        bases.push_back(docs.getChildFile("Recordings"));
        bases.push_back(juce::File::getSpecialLocation(juce::File::userDesktopDirectory));

        auto hasAudioExt = [](const juce::String& p)
        {
            return p.endsWithIgnoreCase(".wav") || p.endsWithIgnoreCase(".aif")
                || p.endsWithIgnoreCase(".aiff") || p.endsWithIgnoreCase(".flac");
        };

        for (const auto& b : bases)
        {
            if (auto f = existing(b.getChildFile(path)); f != juce::File())
                return f;
            if (!hasAudioExt(path))
            {
                for (const char* ext : { ".wav", ".aif", ".aiff", ".flac" })
                    if (auto f = existing(b.getChildFile(path + ext)); f != juce::File())
                        return f;
            }
        }
    }

    // Terakhir: cari berdasarkan nama berkas saja (mis. jalur Windows dibuka di macOS).
    if (!indexBuilt)
    {
        indexBuilt = true;
        const juce::File docs = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("VLT Sadalaras");
        const juce::String wildcard = getAudioWildcard();
        for (const auto& dir : { libraryRoot.getChildFile("Samples"), libraryRoot.getChildFile("Recordings"),
                                 docs.getChildFile("Samples"), docs.getChildFile("Recordings") })
        {
            if (!dir.isDirectory())
                continue;
            for (const auto& f : dir.findChildFiles(juce::File::findFiles, true, wildcard))
                nameIndex.emplace(f.getFileName().toLowerCase(), f);
        }
    }

    const juce::String name = path.fromLastOccurrenceOf("/", false, false).toLowerCase();
    if (const auto it = nameIndex.find(name); it != nameIndex.end())
        return it->second;

    if (!(name.endsWith(".wav") || name.endsWith(".aif") || name.endsWith(".aiff") || name.endsWith(".flac")))
    {
        for (const char* ext : { ".wav", ".aif", ".aiff", ".flac" })
            if (const auto it = nameIndex.find(name + ext); it != nameIndex.end())
                return it->second;
    }
    return {};
}

juce::File SampleBankLoader::findInstrumentImage(const juce::File& libraryRoot,
                                                 InstrumentId instrument)
{
    const auto& info = InstrumentModel::getInfo(instrument);
    const juce::File imagesDir = libraryRoot.getChildFile("Assets").getChildFile("images");
    if (!imagesDir.isDirectory())
        return {};

    static const char* extensions[] = { ".png", ".jpg", ".jpeg" };
    for (const auto* ext : extensions)
    {
        juce::File candidate = imagesDir.getChildFile(juce::String(info.folderName) + ext);
        if (candidate.existsAsFile())
            return candidate;
    }

    // Fallback: match any image whose filename contains the instrument name (e.g. "kendang reog(1).png").
    juce::Array<juce::File> allImages;
    imagesDir.findChildFiles(allImages, juce::File::findFiles, false, "*.png;*.jpg;*.jpeg");
    allImages.sort();

    const juce::String target = juce::String(info.folderName).toLowerCase();
    juce::StringArray aliases;
    aliases.add(target);
    if (instrument == InstrumentId::Kethuk)
        aliases.add("kethuk");

    for (const auto& f : allImages)
    {
        const juce::String lowerName = f.getFileNameWithoutExtension().toLowerCase();
        for (const auto& alias : aliases)
        {
            if (lowerName.contains(alias))
                return f;
        }
    }

    return {};
}
