#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include "SampleBank.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

// Pemutar pola Demo MIDI.
// Semua event disimpan dalam satuan BEAT (bukan detik) sehingga tempo bisa mengikuti
// jam host DAW (AudioPlayHead) maupun tempo internal (Standalone) tanpa mengubah bentuk pola.
class MidiDemoPlayer
{
public:
    struct DemoEvent
    {
        double timeBeats = 0.0;
        juce::MidiMessage message;
    };

    struct DemoSequence
    {
        juce::String name { "Demo Bawaan" };
        double lengthBeats = 8.0;
        std::vector<DemoEvent> events;
    };

    // Tempo acuan ketika pola lama (yang ditulis dalam detik) dikonversi ke beat.
    static constexpr double kBaseBpm = 110.0;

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
            playheadBeats = 0.0;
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
            // Traditional melodic gending phrase across available Laras notes.
            // 16 langkah x 0,5 beat = 8 beat = 2 bar 4/4.
            static constexpr int melSteps[] = { 0, 1, 2, 4, 3, 2, 1, 2, 4, 5, 4, 2, 3, 2, 1, 0 };
            static constexpr float melVel[] = { 0.90f, 0.72f, 0.85f, 0.95f, 0.75f, 0.80f, 0.68f, 0.88f,
                                                0.92f, 1.00f, 0.82f, 0.78f, 0.86f, 0.74f, 0.70f, 0.90f };
            const double stepBeats = 0.5;
            for (int i = 0; i < 16; ++i)
            {
                const int note = playableNotes[static_cast<size_t>(melSteps[i] % count)];
                const double tOn = i * stepBeats;
                const double tOff = tOn + stepBeats * 0.85;
                seq->events.push_back({ tOn,  juce::MidiMessage::noteOn(1, note, melVel[i]) });
                seq->events.push_back({ tOff, juce::MidiMessage::noteOff(1, note) });
            }
            seq->lengthBeats = 16.0 * stepBeats;
        }
        else
        {
            // Rhythmic Obyog / Ponoragan percussion & colotomic demo pattern across all loaded pads
            static constexpr int rhySteps[] = { 0, 2, 1, 2, 0, 3, 4, 2, 0, 2, 1, 4, 3, 2, 5, 0 };
            static constexpr float rhyVel[] = { 0.95f, 0.65f, 0.85f, 0.60f, 0.92f, 0.78f, 0.88f, 0.55f,
                                                0.96f, 0.70f, 0.86f, 0.90f, 0.74f, 0.68f, 0.95f, 0.82f };
            const double stepBeats = (bank->instrument == InstrumentId::Gong) ? 1.0 : 0.5;
            for (int i = 0; i < 16; ++i)
            {
                const int note = playableNotes[static_cast<size_t>(rhySteps[i] % count)];
                const double tOn = i * stepBeats;
                const double tOff = tOn + stepBeats * 0.75;
                seq->events.push_back({ tOn,  juce::MidiMessage::noteOn(1, note, rhyVel[i]) });
                seq->events.push_back({ tOff, juce::MidiMessage::noteOff(1, note) });
            }
            seq->lengthBeats = 16.0 * stepBeats;
        }

        std::sort(seq->events.begin(), seq->events.end(),
                  [](const DemoEvent& a, const DemoEvent& b) { return a.timeBeats < b.timeBeats; });

        const juce::SpinLock::ScopedLockType lock(seqLock);
        activeSequence = std::move(seq);
        customMidiLoaded.store(false);
        playheadBeats = 0.0;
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
            playheadBeats = 0.0;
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

        const double stepBeats = 0.5;
        for (size_t i = 0; i < playableNotes.size(); ++i)
        {
            const double tOn = static_cast<double>(i) * stepBeats;
            const double tOff = tOn + stepBeats * 0.80;
            seq->events.push_back({ tOn,  juce::MidiMessage::noteOn(1, playableNotes[i], 0.90f) });
            seq->events.push_back({ tOff, juce::MidiMessage::noteOff(1, playableNotes[i]) });
        }
        seq->lengthBeats = static_cast<double>(playableNotes.size()) * stepBeats + 0.5;

        std::sort(seq->events.begin(), seq->events.end(),
                  [](const DemoEvent& a, const DemoEvent& b) { return a.timeBeats < b.timeBeats; });

        const juce::SpinLock::ScopedLockType lock(seqLock);
        activeSequence = std::move(seq);
        customMidiLoaded.store(false);
        playheadBeats = 0.0;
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
        double maxTimeSec = 0.0;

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
                        seq->events.push_back({ ts * kBaseBpm / 60.0, m });
                        maxTimeSec = juce::jmax(maxTimeSec, ts);
                    }
                }
            }
        }

        if (seq->events.empty())
            return false;

        std::sort(seq->events.begin(), seq->events.end(),
                  [](const DemoEvent& a, const DemoEvent& b) { return a.timeBeats < b.timeBeats; });
        seq->lengthBeats = juce::jmax(1.0, (maxTimeSec + 0.4) * kBaseBpm / 60.0);

        const juce::SpinLock::ScopedLockType lock(seqLock);
        activeSequence = std::move(seq);
        customMidiLoaded.store(true);
        playheadBeats = 0.0;
        return true;
    }

    void start()
    {
        const juce::SpinLock::ScopedLockType lock(seqLock);
        playheadBeats = 0.0;
        wasHostPlaying = false;
        playing.store(true);
    }

    void stop()
    {
        if (playing.exchange(false))
            needsAllNotesOff.store(true);
    }

    void setTempoBpm(double bpm) noexcept { tempoBpm.store(juce::jlimit(20.0, 300.0, bpm)); }
    double getTempoBpm() const noexcept { return tempoBpm.load(); }

    // Jam host DAW (dipanggil dari processBlock / audio thread).
    void setHostTempo(double bpm, double ppqBeats, bool hostIsPlaying, int beatsPerBar) noexcept
    {
        hostBpm.store(bpm > 0.0 ? bpm : 0.0);
        hostPpqBeats.store(ppqBeats);
        hostPlaying.store(hostIsPlaying);
        hostBeatsPerBar.store(beatsPerBar > 0 ? beatsPerBar : 4);
    }

    double getHostBpm() const noexcept { return hostBpm.load(); }

    void setFollowHostTransport(bool shouldFollow) noexcept { followHostTransport.store(shouldFollow); }
    bool isFollowingHostTransport() const noexcept { return followHostTransport.load(); }

    // Sedang menunggu transport DAW mulai (armed tapi belum berbunyi).
    bool isWaitingForHostTransport() const noexcept
    {
        return playing.load() && followHostTransport.load() && hostBpm.load() > 0.0 && !hostPlaying.load();
    }

    void setLooping(bool shouldLoop) noexcept { looping.store(shouldLoop); }
    bool isLooping() const noexcept { return looping.load(); }

    bool isPlaying() const noexcept { return playing.load(); }
    bool hasCustomMidi() const noexcept { return customMidiLoaded.load(); }
    double getPlayheadBeats() const noexcept { return playheadBeats; }

    juce::String getSequenceName() const
    {
        const juce::SpinLock::ScopedLockType lock(seqLock);
        return activeSequence != nullptr ? activeSequence->name : "Demo MIDI";
    }

    // Menulis pola aktif sebagai berkas MIDI standar dengan tempo map (meta tempo di tick 0).
    bool saveMidiFileWithTempo(const juce::File& targetFile, double bpm) const
    {
        const juce::SpinLock::ScopedLockType lock(seqLock);
        if (activeSequence == nullptr || activeSequence->events.empty())
            return false;

        const int ppq = 480;
        juce::MidiMessageSequence track;
        track.addEvent(juce::MidiMessage::tempoMetaEvent(
                           juce::roundToInt(60000000.0 / juce::jlimit(20.0, 300.0, bpm))), 0.0);
        track.addEvent(juce::MidiMessage::timeSignatureMetaEvent(
                           hostBeatsPerBar.load(), 4), 0.0);
        for (const auto& ev : activeSequence->events)
            track.addEvent(ev.message, juce::jmax(0.0, ev.timeBeats * ppq));
        track.updateMatchedPairs();

        juce::MidiFile mf;
        mf.setTicksPerQuarterNote(ppq);
        mf.addTrack(track);

        targetFile.getParentDirectory().createDirectory();
        targetFile.deleteFile();
        juce::FileOutputStream out(targetFile);
        if (!out.openedOk())
            return false;
        return mf.writeTo(out, 1);
    }

    void renderMidi(juce::MidiBuffer& destBuffer, int numSamples)
    {
        if (needsAllNotesOff.exchange(false))
            destBuffer.addEvent(juce::MidiMessage::allNotesOff(1), 0);

        if (!playing.load() || hostSampleRate <= 0.0 || numSamples <= 0)
            return;

        const double hb = hostBpm.load();
        const bool useHostClock = followHostTransport.load() && hb > 0.0;

        if (useHostClock)
        {
            if (!hostPlaying.load())
            {
                // Transport DAW berhenti: diam dan matikan semua nada sekali saja.
                if (wasHostPlaying)
                {
                    wasHostPlaying = false;
                    destBuffer.addEvent(juce::MidiMessage::allNotesOff(1), 0);
                }
                return;
            }
            wasHostPlaying = true;
        }
        else
        {
            wasHostPlaying = false;
        }

        const juce::SpinLock::ScopedTryLockType lock(seqLock);
        if (!lock.isLocked() || activeSequence == nullptr || activeSequence->events.empty())
            return;

        const double effectiveBpm = useHostClock ? hb : tempoBpm.load();
        if (effectiveBpm <= 0.0)
            return;

        const double blockDurBeats = (static_cast<double>(numSamples) / hostSampleRate) * (effectiveBpm / 60.0);
        if (blockDurBeats <= 0.0)
            return;

        const auto& seq = *activeSequence;
        const double seqLen = juce::jmax(1.0e-6, seq.lengthBeats);

        double blockStartBeats = 0.0;
        if (useHostClock)
        {
            // Phase-lock: posisi pola diturunkan dari posisi bar/beat DAW, jadi selalu di grid.
            const double ppq = hostPpqBeats.load();
            blockStartBeats = std::fmod(ppq, seqLen);
            if (blockStartBeats < 0.0)
                blockStartBeats += seqLen;
        }
        else
        {
            blockStartBeats = playheadBeats;
        }

        const double beatsToSamples = static_cast<double>(numSamples) / blockDurBeats;
        const bool mayWrap = looping.load() || useHostClock;

        for (const auto& ev : seq.events)
        {
            double d = ev.timeBeats - blockStartBeats;
            if (d < 0.0)
            {
                if (!mayWrap)
                    continue;
                d += seqLen;
            }
            if (d >= blockDurBeats)
                continue;
            const int sampleOffset = juce::jlimit(0, numSamples - 1,
                                                  static_cast<int>(d * beatsToSamples));
            destBuffer.addEvent(ev.message, sampleOffset);
        }

        if (!useHostClock)
        {
            playheadBeats = blockStartBeats + blockDurBeats;
            if (playheadBeats >= seqLen)
            {
                if (looping.load())
                {
                    playheadBeats = std::fmod(playheadBeats, seqLen);
                }
                else
                {
                    playing.store(false);
                    needsAllNotesOff.store(true);
                    playheadBeats = 0.0;
                }
            }
        }
    }

private:
    double hostSampleRate = 44100.0;
    mutable juce::SpinLock seqLock;
    std::shared_ptr<DemoSequence> activeSequence;
    double playheadBeats = 0.0;                 // hanya dipakai jam internal (bukan host clock)
    std::atomic<bool> customMidiLoaded { false };
    std::atomic<double> tempoBpm { 110.0 };     // tempo internal (Standalone / manual)
    std::atomic<double> hostBpm { 0.0 };        // 0 = host tidak memberi tempo
    std::atomic<double> hostPpqBeats { 0.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<int> hostBeatsPerBar { 4 };
    std::atomic<bool> followHostTransport { true };
    std::atomic<bool> looping { true };
    std::atomic<bool> playing { false };
    std::atomic<bool> needsAllNotesOff { false };
    bool wasHostPlaying = false;
};
