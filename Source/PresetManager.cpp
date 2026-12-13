#include "PresetManager.h"

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts(apvtsRef)
{
}

void PresetManager::writeFactoryPresetIfMissing(const juce::File& presetsDir,
                                                const juce::String& fileName,
                                                int instrumentIdx, int larasIdx, int varModeIdx,
                                                bool pitet, bool velLayer,
                                                float attack, float decay, float sustain, float release,
                                                float reverbRoom, float reverbMix, float gain)
{
    const juce::File target = presetsDir.getChildFile(fileName);
    if (target.existsAsFile())
        return;

    auto state = apvts.copyState();
    auto setParam = [&state](const juce::String& id, float value)
    {
        for (int i = 0; i < state.getNumChildren(); ++i)
        {
            auto child = state.getChild(i);
            if (child.getProperty("id").toString() == id)
            {
                child.setProperty("value", value, nullptr);
                return;
            }
        }
    };

    setParam("instrument",    static_cast<float>(instrumentIdx));
    setParam("laras",         static_cast<float>(larasIdx));
    setParam("variationMode", static_cast<float>(varModeIdx));
    setParam("pitetMode",     pitet ? 1.0f : 0.0f);
    setParam("velocityLayer", velLayer ? 1.0f : 0.0f);
    setParam("attack",        attack);
    setParam("decay",         decay);
    setParam("sustain",       sustain);
    setParam("release",       release);
    setParam("reverbRoom",    reverbRoom);
    setParam("reverbMix",     reverbMix);
    setParam("gain",          gain);

    if (auto xml = state.createXml())
        xml->writeTo(target);
}

void PresetManager::ensureFactoryPresets(const juce::File& presetsDir)
{
    if (!presetsDir.isDirectory())
        presetsDir.createDirectory();

    // 0:Kendang, 1:Slompret, 2:Gong, 3:Kethuk, 4:Angklung, 5:Bonang, 6:Ketipung, 7:Senggak
    writeFactoryPresetIfMissing(presetsDir, "01_Bonang_Slendro_Pendopo.xml",
                                5, 0, 0, true,  true, 0.003f, 0.45f, 1.0f, 1.20f, 0.62f, 0.28f, 0.82f);
    writeFactoryPresetIfMissing(presetsDir, "02_Kendang_Studio_Kering.xml",
                                0, 0, 0, true,  true, 0.001f, 0.25f, 1.0f, 0.35f, 0.22f, 0.08f, 0.85f);
    writeFactoryPresetIfMissing(presetsDir, "03_Slompret_Pelog_Ekspresif.xml",
                                1, 1, 0, false, true, 0.035f, 0.40f, 0.92f, 0.45f, 0.55f, 0.24f, 0.80f);
    writeFactoryPresetIfMissing(presetsDir, "04_Gong_Ruang_Luas.xml",
                                2, 0, 0, false, true, 0.005f, 1.00f, 1.0f, 3.80f, 0.82f, 0.38f, 0.85f);
    writeFactoryPresetIfMissing(presetsDir, "05_Angklung_Slendro_Hangat.xml",
                                4, 0, 0, false, true, 0.015f, 0.50f, 0.95f, 0.70f, 0.48f, 0.22f, 0.82f);
}

juce::Array<juce::File> PresetManager::listPresets(const juce::File& presetsDir) const
{
    juce::Array<juce::File> files;
    if (presetsDir.isDirectory())
    {
        presetsDir.findChildFiles(files, juce::File::findFiles, false, "*.xml");
        files.sort();
    }
    return files;
}

bool PresetManager::savePreset(const juce::File& presetFile,
                               const juce::StringArray* activePadOrder,
                               const juce::String& lainnyaAlat) const
{
    if (presetFile == juce::File())
        return false;

    presetFile.getParentDirectory().createDirectory();
    auto state = apvts.copyState();
    state.removeProperty("activeInstrumentPadOrder", nullptr);
    state.removeProperty("lainnyaAlat", nullptr);
    if (activePadOrder != nullptr && !activePadOrder->isEmpty())
        state.setProperty("activeInstrumentPadOrder", activePadOrder->joinIntoString("|"), nullptr);
    if (lainnyaAlat.trim().isNotEmpty())
        state.setProperty("lainnyaAlat", lainnyaAlat.trim(), nullptr);

    if (auto xml = state.createXml())
        return xml->writeTo(presetFile);

    return false;
}

bool PresetManager::loadPreset(const juce::File& presetFile,
                               juce::StringArray* outPadOrder,
                               bool* outHasPadOrder,
                               juce::String* outLainnyaAlat,
                               bool* outHasLainnyaAlat)
{
    if (outHasPadOrder != nullptr)    *outHasPadOrder = false;
    if (outHasLainnyaAlat != nullptr) *outHasLainnyaAlat = false;

    if (!presetFile.existsAsFile())
        return false;

    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(presetFile));
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
        return false;

    auto tree = juce::ValueTree::fromXml(*xml);
    if (tree.hasProperty("activeInstrumentPadOrder") && outPadOrder != nullptr)
    {
        outPadOrder->clear();
        const juce::String saved = tree.getProperty("activeInstrumentPadOrder").toString();
        if (saved.isNotEmpty())
            outPadOrder->addTokens(saved, "|", "");
        if (outHasPadOrder != nullptr)
            *outHasPadOrder = true;
    }
    if (tree.hasProperty("lainnyaAlat") && outLainnyaAlat != nullptr)
    {
        *outLainnyaAlat = tree.getProperty("lainnyaAlat").toString().trim();
        if (outHasLainnyaAlat != nullptr)
            *outHasLainnyaAlat = true;
    }

    tree.removeProperty("activeInstrumentPadOrder", nullptr);
    tree.removeProperty("lainnyaAlat", nullptr);

    apvts.replaceState(tree);
    return true;
}
