#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include "SampleBank.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <vector>

class MidiDemoPlayer
{
public:
    struct DemoEvent
    {
        double timeSec = 0.0;
        juce::MidiMessage message;
    };

    struct DemoSequence
    {
        juce::String name { "Demo Bawaan" };
        double lengthSec = 4.0;
        std::vector<DemoEvent> events;
    };

    void prepareToPlay(double sampleRate)
    {
        hostSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
        stop();
    }

    void buildAdaptiveDemoForBank(const std::shared_ptr<LoadedInstrumentBank>& bank,
                                  const juce::String& customDisplayName = {})
    {
        if (bank == nullptr || bank->slots.empty())
        {
            const juce::SpinLock::ScopedLockType lock(seqLock);
            activeSequence.reset();
            customMidiLoaded.store(false);
            playheadSec = 0.0;
            nextEventIdx = 0;
            return;
        }
        auto seq = std::make_shared<DemoSequence>();

        std::vector<int> playableNotes;
        for (const auto& slot : bank->slots)
        {
            if (!slot.variations.empty())
                playableNotes.push_back(slot.midiNote);
        }
        // Fallback to all defined slot MIDI notes even if WAVs aren't loaded yet (lights up pads visually)
        if (playableNotes.empty())
        {
            for (const auto& slot : bank->slots)
                playableNotes.push_back(slot.midiNote);
        }

        const auto& info = InstrumentModel::getInfo(bank->instrument);
        const juce::String instTitle = customDisplayName.trim().isNotEmpty()
                                           ? customDisplayName.trim()
                                           : juce::String(info.displayName);
        seq->name = "Demo MIDI " + instTitle;

        const int count = static_cast<int>(playableNotes.size());
        if (count == 0)
            return;

        if (info.usesLarasScale)
        {
            // Traditional melodic gending phrase across available Laras notes
            static constexpr int melSteps[] = { 0, 1, 2, 4, 3, 2, 1, 2, 4, 5, 4, 2, 3, 2, 1, 0 };
            static constexpr float melVel[] = { 0.90f, 0.72f, 0.85f, 0.95f, 0.75f, 0.80f, 0.68f, 0.88f,
                                                0.92f, 1.00f, 0.82f, 0.78f, 0.86f, 0.74f, 0.70f, 0.90f };
            const double stepSec = 0.28;
            for (int i = 0; i < 16; ++i)
            {
                const int note = playableNotes[static_cast<size_t>(melSteps[i] % count)];
                const double tOn = i * stepSec;
                const double tOff = tOn + stepSec * 0.85;
                seq->events.push_back({ tOn,  juce::MidiMessage::noteOn(1, note, melVel[i]) });
                seq->events.push_back({ tOff, juce::MidiMessage::noteOff(1, note) });
            }
            seq->lengthSec = 16.0 * stepSec + 0.35;
        }
        else
        {
            // Rhythmic Obyog / Ponoragan percussion & colotomic demo pattern across all loaded pads
            static constexpr int rhySteps[] = { 0, 2, 1, 2, 0, 3, 4, 2, 0, 2, 1, 4, 3, 2, 5, 0 };
            static constexpr float rhyVel[] = { 0.95f, 0.65f, 0.85f, 0.60f, 0.92f, 0.78f, 0.88f, 0.55f,
                                                0.96f, 0.70f, 0.86f, 0.90f, 0.74f, 0.68f, 0.95f, 0.82f };
            const double stepSec = (bank->instrument == InstrumentId::Gong) ? 0.65 : 0.22;
            for (int i = 0; i < 16; ++i)
            {
                const int note = playableNotes[static_cast<size_t>(rhySteps[i] % count)];
                const double tOn = i * stepSec;
                const double tOff = tOn + stepSec * 0.75;
                seq->events.push_back({ tOn,  juce::MidiMessage::noteOn(1, note, rhyVel[i]) });
                seq->events.push_back({ tOff, juce::MidiMessage::noteOff(1, note) });
            }
            seq->lengthSec = 16.0 * stepSec + 0.30;
        }

        std::sort(seq->events.begin(), seq->events.end(),
                  [](const DemoEvent& a, const DemoEvent& b) { return a.timeSec < b.timeSec; });

        const juce::SpinLock::ScopedLockType lock(seqLock);
        activeSequence = std::move(seq);
        customMidiLoaded.store(false);
        playheadSec = 0.0;
        nextEventIdx = 0;
    }

    // Memainkan secara berurutan seluruh pad yang sudah memiliki rekaman audio.
    void buildPadPreviewForBank(const std::shared_ptr<LoadedInstrumentBank>& bank,
                                const juce::String& customDisplayName = {})
    {
        if (bank == nullptr || bank->slots.empty())
        {
            const juce::SpinLock::ScopedLockType lock(seqLock);
            activeSequence.reset();
            customMidiLoaded.store(false);
            playheadSec = 0.0;
            nextEventIdx = 0;
            return;
        }
        auto seq = std::make_shared<DemoSequence>();

        std::vector<int> playableNotes;
        for (const auto& slot : bank->slots)
            if (!slot.variations.empty())
                playableNotes.push_back(slot.midiNote);

        if (playableNotes.empty())
            for (const auto& slot : bank->slots)
                playableNotes.push_back(slot.midiNote);

        if (playableNotes.empty())
            return;

        const auto& info = InstrumentModel::getInfo(bank->instrument);
        const juce::String instTitle = customDisplayName.trim().isNotEmpty()
                                           ? customDisplayName.trim()
                                           : juce::String(info.displayName);
        seq->name = "Pratinjau Pad " + instTitle;

        const double stepSec = (bank->instrument == InstrumentId::Gong) ? 0.85 : 0.42;
        for (size_t i = 0; i < playableNotes.size(); ++i)
        {
            const double tOn = static_cast<double>(i) * stepSec;
            const double tOff = tOn + stepSec * 0.80;
            seq->events.push_back({ tOn,  juce::MidiMessage::noteOn(1, playableNotes[i], 0.90f) });
            seq->events.push_back({ tOff, juce::MidiMessage::noteOff(1, playableNotes[i]) });
        }
        seq->lengthSec = static_cast<double>(playableNotes.size()) * stepSec + 0.40;

        std::sort(seq->events.begin(), seq->events.end(),
                  [](const DemoEvent& a, const DemoEvent& b) { return a.timeSec < b.timeSec; });

        const juce::SpinLock::ScopedLockType lock(seqLock);
        activeSequence = std::move(seq);
        customMidiLoaded.store(false);
        playheadSec = 0.0;
        nextEventIdx = 0;
    }

    void clearCustomMidi()
    {
        const juce::SpinLock::ScopedLockType lock(seqLock);
        customMidiLoaded.store(false);
    }

    bool loadMidiFile(const juce::File& midiFile)
    {
        if (!midiFile.existsAsFile())
            return false;

        juce::FileInputStream in(midiFile);
        if (!in.openedOk())
            return false;

        juce::MidiFile mf;
        if (!mf.readFrom(in))
            return false;

        mf.convertTimestampTicksToSeconds();

        auto seq = std::make_shared<DemoSequence>();
        seq->name = midiFile.getFileNameWithoutExtension();
        double maxTime = 0.0;

        for (int t = 0; t < mf.getNumTracks(); ++t)
        {
            if (const auto* track = mf.getTrack(t))
            {
                for (int i = 0; i < track->getNumEvents(); ++i)
                {
                    const auto* ev = track->getEventPointer(i);
                    if (ev == nullptr)
                        continue;
                    const auto& m = ev->message;
                    if (m.isNoteOnOrOff() || m.isPitchWheel() || m.isController())
                    {
                        const double ts = juce::jmax(0.0, m.getTimeStamp());
                        seq->events.push_back({ ts, m });
                        maxTime = juce::jmax(maxTime, ts);
                    }
                }
            }
        }

        if (seq->events.empty())
            return false;

        std::sort(seq->events.begin(), seq->events.end(),
                  [](const DemoEvent& a, const DemoEvent& b) { return a.timeSec < b.timeSec; });
        seq->lengthSec = juce::jmax(1.0, maxTime + 0.4);

        const juce::SpinLock::ScopedLockType lock(seqLock);
        activeSequence = std::move(seq);
        customMidiLoaded.store(true);
        playheadSec = 0.0;
        nextEventIdx = 0;
        return true;
    }

    void start()
    {
        const juce::SpinLock::ScopedLockType lock(seqLock);
        playheadSec = 0.0;
        nextEventIdx = 0;
        playing.store(true);
    }

    void stop()
    {
        if (playing.exchange(false))
            needsAllNotesOff.store(true);
    }

    void setTempoBpm(double bpm) noexcept { tempoBpm.store(juce::jlimit(60.0, 180.0, bpm)); }
    double getTempoBpm() const noexcept { return tempoBpm.load(); }

    void setLooping(bool shouldLoop) noexcept { looping.store(shouldLoop); }
    bool isLooping() const noexcept { return looping.load(); }

    bool isPlaying() const noexcept { return playing.load(); }
    bool hasCustomMidi() const noexcept { return customMidiLoaded.load(); }

    juce::String getSequenceName() const
    {
        const juce::SpinLock::ScopedLockType lock(seqLock);
        return activeSequence != nullptr ? activeSequence->name : "Demo MIDI";
    }

    void renderMidi(juce::MidiBuffer& destBuffer, int numSamples)
    {
        if (needsAllNotesOff.exchange(false))
            destBuffer.addEvent(juce::MidiMessage::allNotesOff(1), 0);

        if (!playing.load() || hostSampleRate <= 0.0)
            return;

        const juce::SpinLock::ScopedTryLockType lock(seqLock);
        if (!lock.isLocked() || activeSequence == nullptr || activeSequence->events.empty())
            return;

        const double tempoScale = tempoBpm.load() / 110.0;
        const double blockDurSec = (static_cast<double>(numSamples) / hostSampleRate) * tempoScale;
        const double blockStart = playheadSec;
        const double blockEnd = blockStart + blockDurSec;

        const auto& events = activeSequence->events;
        while (nextEventIdx < events.size() && events[nextEventIdx].timeSec < blockEnd)
        {
            const double relSec = juce::jmax(0.0, (events[nextEventIdx].timeSec - blockStart) / tempoScale);
            const int sampleOffset = juce::jlimit(0, juce::jmax(0, numSamples - 1),
                                                  static_cast<int>(relSec * hostSampleRate));
            destBuffer.addEvent(events[nextEventIdx].message, sampleOffset);
            ++nextEventIdx;
        }

        playheadSec = blockEnd;
        if (playheadSec >= activeSequence->lengthSec)
        {
            if (looping.load())
            {
                playheadSec = 0.0;
                nextEventIdx = 0;
            }
            else
            {
                playing.store(false);
                needsAllNotesOff.store(true);
                playheadSec = 0.0;
                nextEventIdx = 0;
            }
        }
    }

private:
    double hostSampleRate = 44100.0;
    mutable juce::SpinLock seqLock;
    std::shared_ptr<DemoSequence> activeSequence;
    double playheadSec = 0.0;
    size_t nextEventIdx = 0;
    std::atomic<bool> customMidiLoaded { false };
    std::atomic<double> tempoBpm { 110.0 };
    std::atomic<bool> looping { true };
    std::atomic<bool> playing { false };
    std::atomic<bool> needsAllNotesOff { false };
};
