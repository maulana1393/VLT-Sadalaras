#include "SamplerEngine.h"
#include <cmath>

void SadalarasSamplerEngine::prepareToPlay(double sampleRate)
{
    hostSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    for (auto& voice : voices)
    {
        voice.adsr.setSampleRate(hostSampleRate);
        voice.active = false;
        voice.variation.reset();
    }
}

void SadalarasSamplerEngine::setBank(std::shared_ptr<LoadedInstrumentBank> newBank)
{
    allNotesOff();
    activeBank = std::move(newBank);
    roundRobinCounters.fill(0);
    for (auto& v : manualVariationPerNote)
        v.store(0);
    lastTriggeredMidiNote.store(-1);
    lastTriggeredVariationIndex.store(-1);
}

void SadalarasSamplerEngine::updateParameters(float attack, float decay,
                                              float sustain, float release,
                                              VariationMode mode)
{
    adsrParams.attack = attack;
    adsrParams.decay = decay;
    adsrParams.sustain = sustain;
    adsrParams.release = release;
    variationMode = mode;

    for (auto& voice : voices)
        voice.adsr.setParameters(adsrParams);
}

void SadalarasSamplerEngine::setManualVariationForNote(int midiNote, int variationIndex)
{
    if (midiNote >= 0 && midiNote < 128)
        manualVariationPerNote[static_cast<size_t>(midiNote)].store(juce::jmax(0, variationIndex));
}

int SadalarasSamplerEngine::getManualVariationForNote(int midiNote) const
{
    if (midiNote >= 0 && midiNote < 128)
        return manualVariationPerNote[static_cast<size_t>(midiNote)].load();
    return 0;
}

void SadalarasSamplerEngine::queuePreviewVariation(int midiNote, int variationIndex)
{
    pendingPreviewVariation.store(variationIndex);
    pendingPreviewNote.store(midiNote);
}

void SadalarasSamplerEngine::allNotesOff()
{
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.adsr.reset();
        voice.variation.reset();
    }
}

juce::String SadalarasSamplerEngine::getLastTriggeredInfo() const
{
    const juce::SpinLock::ScopedLockType lock(infoLock);
    return lastTriggeredInfo;
}

void SadalarasSamplerEngine::handleMidiMessage(const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
        startVoice(msg.getNoteNumber(), msg.getFloatVelocity(), -1);
    else if (msg.isNoteOff())
        stopVoice(msg.getNoteNumber());
    else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        allNotesOff();
}

void SadalarasSamplerEngine::startVoice(int midiNote, float velocity, int forcedVariationIndex)
{
    if (activeBank == nullptr || midiNote < 0 || midiNote >= 128)
        return;

    const auto it = activeBank->midiToSlotIndex.find(midiNote);
    if (it == activeBank->midiToSlotIndex.end())
        return;

    const auto& slot = activeBank->slots[it->second];
    lastTriggeredMidiNote.store(midiNote);

    if (slot.variations.empty())
    {
        lastTriggeredVariationIndex.store(-1);
        const juce::SpinLock::ScopedLockType lock(infoLock);
        lastTriggeredInfo = slot.label + " (belum ada variasi .wav di folder " + slot.keyId + "/)";
        return;
    }

    const int numVars = static_cast<int>(slot.variations.size());
    int varIdx = 0;

    if (forcedVariationIndex >= 0)
    {
        varIdx = juce::jlimit(0, numVars - 1, forcedVariationIndex);
    }
    else if (numVars > 1)
    {
        switch (variationMode)
        {
            case VariationMode::Random:
                varIdx = rng.nextInt(numVars);
                break;
            case VariationMode::Manual:
                varIdx = juce::jlimit(0, numVars - 1,
                                      manualVariationPerNote[static_cast<size_t>(midiNote)].load());
                break;
            case VariationMode::RoundRobin:
            default:
                varIdx = roundRobinCounters[static_cast<size_t>(midiNote)]++ % numVars;
                break;
        }
    }

    auto chosen = slot.variations[static_cast<size_t>(varIdx)];
    if (chosen == nullptr)
        return;

    Voice* target = nullptr;
    for (auto& v : voices)
    {
        if (!v.active)
        {
            target = &v;
            break;
        }
    }
    if (target == nullptr)
        target = &voices[0];

    target->active = true;
    target->midiNote = midiNote;
    target->velocity = juce::jlimit(0.05f, 1.0f, velocity);
    target->readPosition = 0.0;
    target->sampleRateRatio = chosen->sampleRate / hostSampleRate;
    target->variation = chosen;
    target->adsr.setSampleRate(hostSampleRate);
    target->adsr.setParameters(adsrParams);
    target->adsr.noteOn();

    lastTriggeredVariationIndex.store(varIdx);
    {
        const juce::SpinLock::ScopedLockType lock(infoLock);
        lastTriggeredInfo = slot.label + "  V" + juce::String(varIdx + 1)
                          + "  [" + chosen->fileName + "]";
    }
}

void SadalarasSamplerEngine::stopVoice(int midiNote)
{
    for (auto& voice : voices)
    {
        if (voice.active && voice.midiNote == midiNote)
            voice.adsr.noteOff();
    }
}

void SadalarasSamplerEngine::renderBlock(juce::AudioBuffer<float>& buffer,
                                         const juce::MidiBuffer& midiMessages)
{
    const int previewNote = pendingPreviewNote.exchange(-1);
    if (previewNote >= 0)
    {
        const int previewVar = pendingPreviewVariation.load();
        startVoice(previewNote, 0.9f, previewVar);
    }

    const int numSamples = buffer.getNumSamples();
    const int numOutChannels = buffer.getNumChannels();

    int currentSample = 0;
    auto midiIt = midiMessages.cbegin();

    while (currentSample < numSamples)
    {
        while (midiIt != midiMessages.cend() && (*midiIt).samplePosition <= currentSample)
        {
            handleMidiMessage((*midiIt).getMessage());
            ++midiIt;
        }

        const int nextEventSample = (midiIt != midiMessages.cend())
                                        ? juce::jmin(numSamples, (*midiIt).samplePosition)
                                        : numSamples;

        for (int s = currentSample; s < nextEventSample; ++s)
        {
            for (auto& voice : voices)
            {
                if (!voice.active || voice.variation == nullptr)
                    continue;

                const auto& src = voice.variation->buffer;
                const int srcLen = src.getNumSamples();
                const int idx0 = static_cast<int>(voice.readPosition);

                if (idx0 >= srcLen - 1)
                {
                    voice.active = false;
                    voice.variation.reset();
                    continue;
                }

                const float frac = static_cast<float>(voice.readPosition - static_cast<double>(idx0));
                const float env = voice.adsr.getNextSample();
                const float gain = voice.velocity * env;
                const int srcChannels = src.getNumChannels();

                for (int ch = 0; ch < numOutChannels; ++ch)
                {
                    const int srcCh = juce::jmin(ch, srcChannels - 1);
                    const float y0 = src.getSample(srcCh, idx0);
                    const float y1 = src.getSample(srcCh, idx0 + 1);
                    const float sample = (y0 + frac * (y1 - y0)) * gain;
                    buffer.addSample(ch, s, sample);
                }

                voice.readPosition += voice.sampleRateRatio;

                if (!voice.adsr.isActive())
                {
                    voice.active = false;
                    voice.variation.reset();
                }
            }
        }

        currentSample = nextEventSample;
    }
}
