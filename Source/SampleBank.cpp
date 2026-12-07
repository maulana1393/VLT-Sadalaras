#include "SampleBank.h"
#include <algorithm>

SampleBankLoader::SampleBankLoader()
{
    formatManager.registerBasicFormats();
}

juce::String SampleBankLoader::stripVariationSuffix(const juce::String& stem)
{
    // Recognizes trailing variation tags such as "_v1", "_v2", "_rr1", "-v2".
    const auto lower = stem.toLowerCase();
    const int lastSep = juce::jmax(lower.lastIndexOfChar('_'), lower.lastIndexOfChar('-'));
    if (lastSep > 0)
    {
        const auto suffix = lower.substring(lastSep + 1);
        if ((suffix.startsWith("v") && suffix.substring(1).containsOnly("0123456789") && suffix.length() > 1)
            || (suffix.startsWith("rr") && suffix.substring(2).containsOnly("0123456789") && suffix.length() > 2))
        {
            return stem.substring(0, lastSep);
        }
    }
    return stem;
}

std::shared_ptr<SampleVariation> SampleBankLoader::loadWavFile(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return nullptr;

    auto variation = std::make_shared<SampleVariation>();
    variation->fileName = file.getFileName();
    variation->sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;

    const int numChannels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));
    const int numSamples = static_cast<int>(juce::jmin<juce::int64>(reader->lengthInSamples, 44100 * 30));

    variation->buffer.setSize(numChannels, numSamples);
    reader->read(&variation->buffer, 0, numSamples, 0, true, numChannels > 1);
    return variation;
}

std::shared_ptr<LoadedInstrumentBank> SampleBankLoader::loadBank(const juce::File& libraryRoot,
                                                                 InstrumentId instrument,
                                                                 Laras laras)
{
    auto bank = std::make_shared<LoadedInstrumentBank>();
    bank->instrument = instrument;
    bank->laras = laras;

    const auto& info = InstrumentModel::getInfo(instrument);
    const juce::String larasDirName = (laras == Laras::Slendro) ? "slendro" : "pelog";

    juce::File samplesDir = libraryRoot.getChildFile("Samples")
                                       .getChildFile(larasDirName)
                                       .getChildFile(info.folderName);

    if (!samplesDir.isDirectory() || samplesDir.findChildFiles(juce::File::findFiles, false, "*.wav").isEmpty())
    {
        juce::File commonDir = libraryRoot.getChildFile("Samples")
                                          .getChildFile("common")
                                          .getChildFile(info.folderName);
        if (commonDir.isDirectory())
            samplesDir = commonDir;
    }

    juce::Array<juce::File> wavFiles;
    if (samplesDir.isDirectory())
    {
        samplesDir.findChildFiles(wavFiles, juce::File::findFiles, false, "*.wav");
        wavFiles.sort();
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

        // Match files by keyId prefix (e.g. "1_1.wav", "2_5_v2.wav", "3_7_rr1.wav").
        // Any unmatched files fall back sequentially into empty slots.
        std::vector<juce::File> unmatched;

        for (const auto& file : wavFiles)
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
    }
    else
    {
        // Percussion / Kolotomis / Senggak: group variations by base stem and map to MIDI notes from C3 (48).
        std::map<juce::String, size_t> stemToSlot;

        for (const auto& file : wavFiles)
        {
            const juce::String stem = stripVariationSuffix(file.getFileNameWithoutExtension());
            const juce::String key = stem.toLowerCase();

            auto var = loadWavFile(file);
            if (var == nullptr)
                continue;

            auto it = stemToSlot.find(key);
            if (it == stemToSlot.end())
            {
                SampleSlot slot;
                slot.midiNote = 48 + static_cast<int>(bank->slots.size());
                slot.keyId = key;
                slot.label = stem.replaceCharacter('_', ' ');
                slot.octave = 1;
                slot.variations.push_back(std::move(var));

                const size_t idx = bank->slots.size();
                stemToSlot[key] = idx;
                bank->midiToSlotIndex[slot.midiNote] = idx;
                bank->slots.push_back(std::move(slot));
            }
            else
            {
                bank->slots[it->second].variations.push_back(std::move(var));
            }

            bank->totalAudioFiles++;
        }

        // Provide default labeled pad placeholders when no WAV files are placed yet.
        if (bank->slots.empty())
        {
            juce::StringArray defaults;
            switch (instrument)
            {
                case InstrumentId::Kendang:  defaults = { "Dung", "Tak", "Dang", "Tong", "Ket", "Dlang" }; break;
                case InstrumentId::Ketipung: defaults = { "Dung", "Tak", "Tong", "Plak" }; break;
                case InstrumentId::Gong:     defaults = { "Gong Ageng", "Gong Suwukan", "Kempul" }; break;
                case InstrumentId::Kethuk:   defaults = { "Kethuk", "Kempyang" }; break;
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

    static const char* extensions[] = { ".png", ".jpg", ".jpeg", ".webp" };
    for (const auto* ext : extensions)
    {
        juce::File candidate = imagesDir.getChildFile(juce::String(info.folderName) + ext);
        if (candidate.existsAsFile())
            return candidate;
    }

    return {};
}
