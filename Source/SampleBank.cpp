#include "SampleBank.h"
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
        const bool isVelTag = (suffix == "soft" || suffix == "pelan" || suffix == "pp" || suffix == "p" || suffix == "low"
                            || suffix == "med" || suffix == "medium" || suffix == "sedang" || suffix == "mf" || suffix == "mid"
                            || suffix == "hard" || suffix == "keras" || suffix == "ff" || suffix == "f" || suffix == "high");

        if (isVarTag || isVelTag)
            result = result.substring(0, lastSep);
        else
            break;
    }

    return result;
}

std::shared_ptr<SampleVariation> SampleBankLoader::loadWavFile(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return nullptr;

    auto variation = std::make_shared<SampleVariation>();
    variation->fileName = file.getFileName();
    variation->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    variation->velocityLayer = detectVelocityLayer(file.getFileNameWithoutExtension());

    const int numChannels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));
    const int numSamples = static_cast<int>(juce::jmin<juce::int64>(reader->lengthInSamples, 44100 * 30));

    variation->buffer.setSize(numChannels, numSamples);
    reader->read(&variation->buffer, 0, numSamples, 0, true, numChannels > 1);
    return variation;
}

std::shared_ptr<LoadedInstrumentBank> SampleBankLoader::loadBank(const juce::File& libraryRoot,
                                                                 InstrumentId instrument,
                                                                 Laras laras,
                                                                 const SamplingSession* session)
{
    auto bank = std::make_shared<LoadedInstrumentBank>();
    bank->instrument = instrument;
    bank->laras = laras;

    const auto& info = InstrumentModel::getInfo(instrument);
    const juce::String larasDirName = (laras == Laras::Slendro) ? "slendro" : "pelog";

    auto rowMatchesInstrument = [instrument, &info](const SamplingSessionRow& r)
    {
        if (r.instrumen.trim().isEmpty())
            return false;
        if (r.instrumen.containsIgnoreCase(info.displayName)
            || r.instrumen.containsIgnoreCase(info.folderName))
            return true;
        if (instrument == InstrumentId::Kethuk && r.instrumen.containsIgnoreCase("kethuk"))
            return true;
        return false;
    };

    juce::File samplesDir = libraryRoot.getChildFile("Samples")
                                       .getChildFile(larasDirName)
                                       .getChildFile(info.folderName);

    auto hasAnyWavRecursive = [](const juce::File& dir)
    {
        return dir.isDirectory()
            && !dir.findChildFiles(juce::File::findFiles, true, "*.wav").isEmpty();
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
            noteDir.findChildFiles(noteWavs, juce::File::findFiles, false, "*.wav");
            noteWavs.sort();

            for (const auto& file : noteWavs)
            {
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
            samplesDir.findChildFiles(topLevelWavs, juce::File::findFiles, false, "*.wav");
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

        // 3. Also load any WAVs linked via Sesi Excel matching melodic keyId or technique name
        if (session != nullptr)
        {
            for (const auto& row : session->rows)
            {
                if (!rowMatchesInstrument(row) || row.wavPath.trim().isEmpty())
                    continue;

                const juce::File wavFile(row.wavPath.trim());
                if (!wavFile.existsAsFile())
                    continue;

                const juce::String rowKey = row.teknikArtikulasi.trim();
                for (auto& slot : bank->slots)
                {
                    if (rowKey.equalsIgnoreCase(slot.keyId)
                        || rowKey.startsWithIgnoreCase(slot.keyId + "_")
                        || rowKey.equalsIgnoreCase(slot.label))
                    {
                        if (auto var = loadWavFile(wavFile))
                        {
                            slot.variations.push_back(std::move(var));
                            bank->totalAudioFiles++;
                        }
                        break;
                    }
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
            slot.midiNote = 48 + static_cast<int>(bank->slots.size());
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
                subDir.findChildFiles(subWavs, juce::File::findFiles, false, "*.wav");
                subWavs.sort();

                for (const auto& file : subWavs)
                {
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

            // 2. Also load flat WAV files grouped by stem (e.g. dung_v1.wav, dung_v2.wav).
            juce::Array<juce::File> topWavs;
            samplesDir.findChildFiles(topWavs, juce::File::findFiles, false, "*.wav");
            topWavs.sort();

            for (const auto& file : topWavs)
            {
                const juce::String stem = stripVariationSuffix(file.getFileNameWithoutExtension());
                const juce::String key = stem.toLowerCase();
                if (auto var = loadWavFile(file))
                {
                    auto& slot = getOrCreateSlot(key, stem.replaceCharacter('_', ' '));
                    slot.variations.push_back(std::move(var));
                    bank->totalAudioFiles++;
                }
            }
        }

        // 3. Merge rows from Sesi Excel (automatically adds new pads for every Teknik/Artikulasi
        //    and loads any linked .wav files into that pad's variation list!)
        if (session != nullptr)
        {
            for (const auto& row : session->rows)
            {
                if (!rowMatchesInstrument(row))
                    continue;

                const juce::String label = row.teknikArtikulasi.trim();
                if (label.isEmpty())
                    continue;

                const juce::String key = label.toLowerCase().replaceCharacter(' ', '_');
                auto& slot = getOrCreateSlot(key, label);

                if (row.wavPath.trim().isNotEmpty())
                {
                    const juce::File wavFile(row.wavPath.trim());
                    if (wavFile.existsAsFile())
                    {
                        if (auto var = loadWavFile(wavFile))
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

    return bank;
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
