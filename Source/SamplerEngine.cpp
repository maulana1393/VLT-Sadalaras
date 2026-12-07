#include "SamplerEngine.h"
#include <cmath>
#include <vector>

void SadalarasSamplerEngine::prepareToPlay(double sampleRate)
{
    hostSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    // Natural ~18 ms pitet/mute damping ramp to avoid clicks.
    pitetDecayPerSample = static_cast<float>(1.0 / juce::jmax(1.0, hostSampleRate * 0.018));

    for (auto& voice : voices)
    {
        voice.adsr.setSampleRate(hostSampleRate);
        voice.active = false;
        voice.pitetDamping = false;
        voice.pitetGain = 1.0f;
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
                                              VariationMode mode,
                                              bool pitetEnabled,
                                              bool velocityLayeringEnabled,
                                              float finePitchCents)
{
    adsrParams.attack = attack;
    adsrParams.decay = decay;
    adsrParams.sustain = sustain;
    adsrParams.release = release;
    variationMode = mode;
    pitetMode = pitetEnabled;
    velocityLayering = velocityLayeringEnabled;
    pitchMultiplier = std::pow(2.0, static_cast<double>(finePitchCents) / 1200.0);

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
        voice.pitetDamping = false;
        voice.pitetGain = 1.0f;
        voice.adsr.reset();
        voice.variation.reset();
    }
}

void SadalarasSamplerEngine::dampActiveVoicesForPitet()
{
    for (auto& voice : voices)
    {
        if (voice.active)
            voice.pitetDamping = true;
    }
}

VelocityLayer SadalarasSamplerEngine::velocityToLayer(float velocity) noexcept
{
    if (velocity < 0.42f)
        return VelocityLayer::Soft;
    if (velocity <= 0.78f)
        return VelocityLayer::Medium;
    return VelocityLayer::Hard;
}

juce::String SadalarasSamplerEngine::layerToLabel(VelocityLayer layer)
{
    switch (layer)
    {
        case VelocityLayer::Soft:   return "Pelan";
        case VelocityLayer::Medium: return "Sedang";
        case VelocityLayer::Hard:   return "Keras";
        case VelocityLayer::Any:
        default:                    return {};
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
    else
    {
        // Build candidate list filtered by velocity layer if enabled and velocity-tagged files exist.
        std::vector<int> candidates;
        if (velocityLayering)
        {
            const VelocityLayer targetLayer = velocityToLayer(velocity);
            bool hasAnyTagged = false;
            for (int i = 0; i < numVars; ++i)
            {
                if (slot.variations[static_cast<size_t>(i)]->velocityLayer != VelocityLayer::Any)
                {
                    hasAnyTagged = true;
                    if (slot.variations[static_cast<size_t>(i)]->velocityLayer == targetLayer)
                        candidates.push_back(i);
                }
            }

            // If tagged files exist but this specific layer is empty, fall back to nearest layer.
            if (hasAnyTagged && candidates.empty())
            {
                int bestDist = 99;
                for (int i = 0; i < numVars; ++i)
                {
                    const auto vl = slot.variations[static_cast<size_t>(i)]->velocityLayer;
                    if (vl == VelocityLayer::Any)
                        continue;
                    const int d = std::abs(static_cast<int>(vl) - static_cast<int>(targetLayer));
                    if (d < bestDist)
                    {
                        bestDist = d;
                        candidates.clear();
                        candidates.push_back(i);
                    }
                    else if (d == bestDist)
                    {
                        candidates.push_back(i);
                    }
                }
            }
        }

        if (candidates.empty())
        {
            candidates.reserve(static_cast<size_t>(numVars));
            for (int i = 0; i < numVars; ++i)
                candidates.push_back(i);
        }

        const int candCount = static_cast<int>(candidates.size());
        if (candCount == 1)
        {
            varIdx = candidates[0];
        }
        else
        {
            switch (variationMode)
            {
                case VariationMode::Random:
                    varIdx = candidates[static_cast<size_t>(rng.nextInt(candCount))];
                    break;
                case VariationMode::Manual:
                {
                    const int manualIdx = manualVariationPerNote[static_cast<size_t>(midiNote)].load();
                    varIdx = juce::jlimit(0, numVars - 1, manualIdx);
                    break;
                }
                case VariationMode::RoundRobin:
                default:
                {
                    const int rr = roundRobinCounters[static_cast<size_t>(midiNote)]++ % candCount;
                    varIdx = candidates[static_cast<size_t>(rr)];
                    break;
                }
            }
        }
    }

    auto chosen = slot.variations[static_cast<size_t>(varIdx)];
    if (chosen == nullptr)
        return;

    if (pitetMode)
        dampActiveVoicesForPitet();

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
    target->pitetDamping = false;
    target->pitetGain = 1.0f;
    target->midiNote = midiNote;
    target->velocity = juce::jlimit(0.08f, 1.0f, velocity);
    target->readPosition = 0.0;
    target->sampleRateRatio = chosen->sampleRate / hostSampleRate;
    target->variation = chosen;
    target->adsr.setSampleRate(hostSampleRate);
    target->adsr.setParameters(adsrParams);
    target->adsr.noteOn();

    lastTriggeredVariationIndex.store(varIdx);
    {
        const juce::String velTag = layerToLabel(chosen->velocityLayer);
        const juce::String velSuffix = velTag.isNotEmpty() ? (" (" + velTag + ")") : "";
        const juce::SpinLock::ScopedLockType lock(infoLock);
        lastTriggeredInfo = slot.label + "  V" + juce::String(varIdx + 1) + velSuffix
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
        startVoice(previewNote, 0.85f, previewVar);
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

                if (voice.pitetDamping)
                {
                    voice.pitetGain -= pitetDecayPerSample;
                    if (voice.pitetGain <= 0.0f)
                    {
                        voice.active = false;
                        voice.pitetDamping = false;
                        voice.variation.reset();
                        continue;
                    }
                }

                const float frac = static_cast<float>(voice.readPosition - static_cast<double>(idx0));
                const float env = voice.adsr.getNextSample();
                const float gain = voice.velocity * env * voice.pitetGain;
                const int srcChannels = src.getNumChannels();

                for (int ch = 0; ch < numOutChannels; ++ch)
                {
                    const int srcCh = juce::jmin(ch, srcChannels - 1);
                    const float y0 = src.getSample(srcCh, idx0);
                    const float y1 = src.getSample(srcCh, idx0 + 1);
                    const float sample = (y0 + frac * (y1 - y0)) * gain;
                    buffer.addSample(ch, s, sample);
                }

                voice.readPosition += voice.sampleRateRatio * pitchMultiplier;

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
