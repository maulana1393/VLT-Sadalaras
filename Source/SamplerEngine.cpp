#include "SamplerEngine.h"
#include "TimeStretch.h"
#include <cmath>
#include <vector>

void SadalarasSamplerEngine::prepareToPlay(double sampleRate)
{
    hostSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    pitetDecayPerSample = static_cast<float>(1.0 / juce::jmax(1.0, hostSampleRate * 0.018));

    pitchRatioSmoothed.reset(hostSampleRate, 0.015);
    pitchRatioSmoothed.setCurrentAndTargetValue(1.0);
    ombakRatioOffsetSmoothed.reset(hostSampleRate, 0.020);
    ombakRatioOffsetSmoothed.setCurrentAndTargetValue(0.0);
    pitchBendCents = 0.0;

    for (auto& voice : voices)
    {
        voice.adsr.setSampleRate(hostSampleRate);
        voice.active = false;
        voice.oneShot = false;
        voice.pitetDamping = false;
        voice.pitetGain = 1.0f;
        voice.variation.reset();
        voice.tempoRatio = 1.0;
        voice.wsolaActive = false;
        voice.frameActive[0] = voice.frameActive[1] = false;
    }
    activeVoiceCount.store(0);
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
    {
        const juce::SpinLock::ScopedLockType lock(infoLock);
        lastTriggeredVariation.reset();
    }
}

void SadalarasSamplerEngine::updateParameters(float attack, float decay,
                                              float sustain, float release,
                                              VariationMode mode,
                                              bool pitetEnabled,
                                              bool velocityLayeringEnabled,
                                              float finePitchCents,
                                              float ombakCents,
                                              int velocityCurveMode)
{
    adsrParams.attack = attack;
    adsrParams.decay = decay;
    adsrParams.sustain = sustain;
    adsrParams.release = release;
    variationMode = mode;
    pitetMode = pitetEnabled;
    velocityLayering = velocityLayeringEnabled;
    velocityCurve = juce::jlimit(0, 2, velocityCurveMode);
    finePitchCentsTarget = static_cast<double>(finePitchCents);
    ombakCentsTarget = static_cast<double>(juce::jlimit(0.0f, 25.0f, ombakCents));

    const double totalCents = finePitchCentsTarget + pitchBendCents
                            + (virtualPitchBendNorm.load() * 200.0);
    pitchRatioSmoothed.setTargetValue(std::pow(2.0, totalCents / 1200.0));

    const double halfOmbakRatio = std::pow(2.0, (ombakCentsTarget * 0.5) / 1200.0) - 1.0;
    ombakRatioOffsetSmoothed.setTargetValue(halfOmbakRatio);

    for (auto& voice : voices)
        if (!voice.oneShot)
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

void SadalarasSamplerEngine::setVirtualPitchBend(double normalizedMinusOneToOne)
{
    virtualPitchBendNorm.store(juce::jlimit(-1.0, 1.0, normalizedMinusOneToOne));
}

void SadalarasSamplerEngine::allNotesOff()
{
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.oneShot = false;
        voice.pitetDamping = false;
        voice.pitetGain = 1.0f;
        voice.adsr.reset();
        voice.variation.reset();
        voice.wsolaActive = false;
        voice.frameActive[0] = voice.frameActive[1] = false;
    }
    activeVoiceCount.store(0);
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

std::shared_ptr<SampleVariation> SadalarasSamplerEngine::getLastTriggeredVariation() const
{
    const juce::SpinLock::ScopedLockType lock(infoLock);
    return lastTriggeredVariation;
}

void SadalarasSamplerEngine::setGlobalPlaybackDefaults(float startMs, bool oneShot) noexcept
{
    globalStartMs.store(juce::jlimit(0.0f, 1000.0f, startMs));
    globalOneShot.store(oneShot);
}

double SadalarasSamplerEngine::getVoiceStartOffsetSamplesForTest(int voiceIndex) const noexcept
{
    if (voiceIndex < 0 || voiceIndex >= kMaxVoices)
        return -1.0;
    return voices[static_cast<size_t>(voiceIndex)].readPosLeft;
}

double SadalarasSamplerEngine::getVoiceFrameStartForTest(int voiceIndex) const noexcept
{
    if (voiceIndex < 0 || voiceIndex >= kMaxVoices)
        return -1.0;
    const auto& voice = voices[static_cast<size_t>(voiceIndex)];
    if (!voice.wsolaActive || !voice.frameActive[0])
        return -1.0;
    return voice.frameStartSrc[0];
}

float SadalarasSamplerEngine::readHermiteSample(const juce::AudioBuffer<float>& buf,
                                                int channel, double pos) noexcept
{
    const int len = buf.getNumSamples();
    const int i1 = static_cast<int>(pos);
    if (i1 < 0 || i1 >= len)
        return 0.0f;

    const float* data = buf.getReadPointer(channel);
    const int i0 = juce::jmax(0, i1 - 1);
    const int i2 = juce::jmin(len - 1, i1 + 1);
    const int i3 = juce::jmin(len - 1, i1 + 2);

    const float y0 = data[i0];
    const float y1 = data[i1];
    const float y2 = data[i2];
    const float y3 = data[i3];
    const float t = static_cast<float>(pos - static_cast<double>(i1));

    // 4-point, 3rd-order Hermite (Catmull-Rom) interpolation
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * t + c2) * t + c1) * t + c0;
}

void SadalarasSamplerEngine::handleMidiMessage(const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
        startVoice(msg.getNoteNumber(), msg.getFloatVelocity(), -1);
    else if (msg.isNoteOff())
        stopVoice(msg.getNoteNumber());
    else if (msg.isPitchWheel())
    {
        // Smooth +/- 200 cents (2 semitones) expressive pitch bend
        const double norm = (static_cast<double>(msg.getPitchWheelValue()) - 8192.0) / 8192.0;
        pitchBendCents = norm * 200.0;
        const double totalCents = finePitchCentsTarget + pitchBendCents
                                + (virtualPitchBendNorm.load() * 200.0);
        pitchRatioSmoothed.setTargetValue(std::pow(2.0, totalCents / 1200.0));
    }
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
        lastTriggeredVariation.reset();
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

    float curvedVel = juce::jlimit(0.05f, 1.0f, velocity);
    if (velocityCurve == 0)      curvedVel = std::sqrt(curvedVel);          // Soft (sensitive)
    else if (velocityCurve == 2) curvedVel = curvedVel * curvedVel;         // Hard (punchy dynamics)

    const float effectiveStartMs = slot.startOverridden ? slot.startMs : globalStartMs.load();
    const bool oneShot = slot.modeOverridden ? (slot.playbackMode == PlaybackMode::OneShot)
                                             : globalOneShot.load();
    const int srcLen = juce::jmax(1, chosen->buffer.getNumSamples());
    const double startSamples = juce::jlimit(0.0,
                                             static_cast<double>(juce::jmax(0, srcLen - 32)),
                                             static_cast<double>(effectiveStartMs) * 0.001 * chosen->sampleRate);

    target->active = true;
    target->oneShot = oneShot;
    target->pitetDamping = false;
    target->pitetGain = 1.0f;
    target->midiNote = midiNote;
    target->velocity = juce::jlimit(0.08f, 1.0f, curvedVel);
    target->readPosLeft = startSamples;
    target->readPosRight = startSamples;
    target->sampleRateRatio = chosen->sampleRate / hostSampleRate;
    target->variation = chosen;

    // Sinkron tempo per rekaman: BPM asli dari tag nama (atau setelan manual per pad),
    // lalu durasi disesuaikan ke BPM efektif (host DAW / tempo internal).
    const double hostBpm = tempoBpm.load();
    const double sourceBpm = slot.sourceBpmOverridden
                                 ? slot.sourceBpm
                                 : (chosen->detectedBpm > 0.0 ? chosen->detectedBpm : slot.sourceBpm);
    double ratio = 1.0;
    if (sourceBpm > 0.0 && hostBpm > 0.0)
        ratio = juce::jlimit(0.25, 4.0, hostBpm / sourceBpm);

    target->tempoRatio = ratio;
    target->wsolaActive = (slot.stretchMode == TempoStretchMode::JagaNada)
                       && std::abs(ratio - 1.0) > 0.002;
    target->frameActive[0] = target->frameActive[1] = false;
    if (target->wsolaActive)
    {
        target->wsolaOutCount = 0.0;
        target->frameStartSrc[0] = startSamples;
        target->framePosL[0] = startSamples;
        target->framePosR[0] = startSamples;
        target->frameStartOut[0] = 0.0;
        target->frameActive[0] = true;
        target->latestFrame = 0;
    }

    target->adsr.setSampleRate(hostSampleRate);
    // One-shot tidak boleh ikut meredup oleh Sustain/Release: putar penuh pada level penuh.
    auto voiceEnv = adsrParams;
    if (oneShot)
        voiceEnv.sustain = 1.0f;
    target->adsr.setParameters(voiceEnv);
    target->adsr.noteOn();

    lastTriggeredVariationIndex.store(varIdx);
    triggerCount.fetch_add(1);
    {
        const juce::String velTag = layerToLabel(chosen->velocityLayer);
        const juce::String velSuffix = velTag.isNotEmpty() ? (" (" + velTag + ")") : "";
        const juce::SpinLock::ScopedLockType lock(infoLock);
        lastTriggeredInfo = slot.label + "  V" + juce::String(varIdx + 1) + velSuffix
                          + "  [" + chosen->fileName + "]";
        lastTriggeredVariation = chosen;
    }
}

void SadalarasSamplerEngine::stopVoice(int midiNote)
{
    for (auto& voice : voices)
    {
        if (voice.active && !voice.oneShot && voice.midiNote == midiNote)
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
            const double pitchRatio = pitchRatioSmoothed.getNextValue();
            const double ombakOffset = ombakRatioOffsetSmoothed.getNextValue();
            const bool ombakActive = (ombakOffset > 0.00001);

            for (auto& voice : voices)
            {
                if (!voice.active || voice.variation == nullptr)
                    continue;

                const auto& src = voice.variation->buffer;
                const int srcLen = src.getNumSamples();
                const int srcChannels = src.getNumChannels();
                const int chR = juce::jmin(1, srcChannels - 1);

                if (!voice.wsolaActive
                    && voice.readPosLeft >= static_cast<double>(srcLen - 1)
                    && voice.readPosRight >= static_cast<double>(srcLen - 1))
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

                const float env = voice.adsr.getNextSample();
                const float gain = voice.velocity * env * voice.pitetGain;

                const double baseStep = voice.sampleRateRatio * pitchRatio;
                const double stepL = ombakActive ? baseStep * (1.0 - ombakOffset) : baseStep;
                const double stepR = ombakActive ? baseStep * (1.0 + ombakOffset) : baseStep;

                if (voice.wsolaActive)
                {
                    // Jaga Nada: dua frame WSOLA di-overlap-add. Step baca tetap natural
                    // (nada tidak berubah); posisi awal frame berikut digeser mengikuti tempo.
                    using namespace SadalarasTimeStretch;
                    const int latest = voice.latestFrame;
                    if (voice.wsolaOutCount - voice.frameStartOut[latest] >= static_cast<double>(kHopLength))
                    {
                        const double naturalCont = voice.framePosL[latest];
                        const double nominalD = naturalCont + kHopLength * baseStep * (voice.tempoRatio - 1.0);
                        if (nominalD < static_cast<double>(srcLen - 1))
                        {
                            const int natInt = juce::jlimit(0, srcLen - 1, static_cast<int>(naturalCont));
                            const int nomInt = static_cast<int>(nominalD);
                            const int delta = findBestCorrelationOffset(src, natInt, nomInt, kHopLength / 2, kSearchRadius);
                            const double newStart = juce::jlimit(0.0,
                                                                 static_cast<double>(juce::jmax(0, srcLen - 2)),
                                                                 static_cast<double>(nomInt + delta));
                            const int next = 1 - latest;
                            voice.frameStartSrc[next] = newStart;
                            voice.framePosL[next] = newStart;
                            voice.framePosR[next] = newStart;
                            voice.frameStartOut[next] = voice.wsolaOutCount;
                            voice.frameActive[next] = true;
                            voice.latestFrame = next;
                        }
                    }

                    float mixL = 0.0f;
                    float mixR = 0.0f;
                    for (int fi = 0; fi < 2; ++fi)
                    {
                        if (!voice.frameActive[fi])
                            continue;
                        const double local = voice.wsolaOutCount - voice.frameStartOut[fi];
                        if (local < 0.0)
                            continue;
                        if (local >= static_cast<double>(kFrameLength))
                        {
                            voice.frameActive[fi] = false;
                            continue;
                        }
                        const int li = static_cast<int>(local);
                        const float w = (voice.frameStartOut[fi] <= 0.0 && li < kHopLength)
                                            ? 1.0f
                                            : hannWeight(li);
                        const float sL = readHermiteSample(src, 0, voice.framePosL[fi]);
                        const float sR = readHermiteSample(src, chR, ombakActive ? voice.framePosR[fi] : voice.framePosL[fi]);
                        mixL += sL * w;
                        mixR += sR * w;
                    }

                    if (numOutChannels >= 2)
                    {
                        buffer.addSample(0, s, mixL * gain);
                        buffer.addSample(1, s, mixR * gain);
                    }
                    else if (numOutChannels == 1)
                    {
                        buffer.addSample(0, s, 0.5f * (mixL + mixR) * gain);
                    }

                    for (int fi = 0; fi < 2; ++fi)
                    {
                        if (!voice.frameActive[fi])
                            continue;
                        voice.framePosL[fi] += stepL;
                        voice.framePosR[fi] += stepR;
                    }
                    voice.wsolaOutCount += 1.0;

                    if ((!voice.frameActive[0] && !voice.frameActive[1]) || !voice.adsr.isActive())
                    {
                        voice.active = false;
                        voice.wsolaActive = false;
                        voice.variation.reset();
                    }
                    continue;
                }

                // Varispeed: kecepatan baca mengikuti rasio tempo (nada ikut bergeser).
                const double stepLOut = stepL * voice.tempoRatio;
                const double stepROut = stepR * voice.tempoRatio;

                if (numOutChannels >= 2)
                {
                    const int chL = 0;
                    const float sampleL = readHermiteSample(src, chL, voice.readPosLeft) * gain;
                    const float sampleR = readHermiteSample(src, chR, ombakActive ? voice.readPosRight : voice.readPosLeft) * gain;
                    buffer.addSample(0, s, sampleL);
                    buffer.addSample(1, s, sampleR);
                }
                else if (numOutChannels == 1)
                {
                    const float sampleL = readHermiteSample(src, 0, voice.readPosLeft) * gain;
                    const float sampleM = ombakActive
                        ? 0.5f * (sampleL + readHermiteSample(src, 0, voice.readPosRight) * gain)
                        : sampleL;
                    buffer.addSample(0, s, sampleM);
                }

                voice.readPosLeft += stepLOut;
                voice.readPosRight += stepROut;

                if (!voice.adsr.isActive())
                {
                    voice.active = false;
                    voice.variation.reset();
                }
            }
        }

        currentSample = nextEventSample;
    }

    int running = 0;
    for (const auto& voice : voices)
    {
        if (voice.active)
            ++running;
    }
    activeVoiceCount.store(running);
}
