#include "TrackGrid10.h"

namespace mbp
{
    TrackGrid10::TrackGrid10()
    {
        resetTracks();
        selection.selectSingle(0);
    }

    void TrackGrid10::resetTracks()
    {
        for (int i = 0; i < kNumMidiTracks; ++i)
        {
            auto& tr = tracks[static_cast<size_t>(i)];
            tr.trackIndex = i;
            tr.name = "Track " + juce::String(i + 1);
            tr.inputSource = (i == 0) ? TrackInputSource::BuiltInEngine
                           : (i < 4)  ? TrackInputSource::MidiNoteInput
                           : (i < 7)  ? TrackInputSource::HostDAWRouting
                                      : TrackInputSource::PhraseGenerator;
            tr.midiChannel = (i % 16) + 1;
            tr.gainDb = 0.0f;
            tr.pan = 0.0f;
            tr.muted = false;
            tr.solo = false;
            tr.active = true;
        }
        sampleCursor = 0;
        lastStepTriggered = -1;
    }

    void TrackGrid10::setTrackInputSource(int trackIndex, TrackInputSource source) noexcept
    {
        if (trackIndex >= 0 && trackIndex < kNumMidiTracks)
            tracks[static_cast<size_t>(trackIndex)].inputSource = source;
    }

    void TrackGrid10::setSelectedTracksInputSource(TrackInputSource source) noexcept
    {
        for (int idx : selection.selectedIndices)
            setTrackInputSource(idx, source);
    }

    void TrackGrid10::setSoloForSelected(bool soloState) noexcept
    {
        for (int idx : selection.selectedIndices)
        {
            if (idx >= 0 && idx < kNumMidiTracks)
                tracks[static_cast<size_t>(idx)].solo = soloState;
        }
    }

    void TrackGrid10::setMuteForSelected(bool muteState) noexcept
    {
        for (int idx : selection.selectedIndices)
        {
            if (idx >= 0 && idx < kNumMidiTracks)
                tracks[static_cast<size_t>(idx)].muted = muteState;
        }
    }

    void TrackGrid10::clearAllTracks() noexcept
    {
        for (auto& tr : tracks)
        {
            tr.muted = false;
            tr.solo = false;
            tr.gainDb = 0.0f;
            tr.pan = 0.0f;
        }
    }

    void TrackGrid10::randomizeSelectedTracks(uint32_t seed) noexcept
    {
        juce::Random rng(static_cast<juce::int64>(seed));
        const TrackInputSource sources[4] = {
            TrackInputSource::BuiltInEngine,
            TrackInputSource::MidiNoteInput,
            TrackInputSource::HostDAWRouting,
            TrackInputSource::PhraseGenerator
        };

        for (int idx : selection.selectedIndices)
        {
            if (idx >= 0 && idx < kNumMidiTracks)
            {
                auto& tr = tracks[static_cast<size_t>(idx)];
                tr.inputSource = sources[rng.nextInt(4)];
                tr.pan = rng.nextFloat() * 0.6f - 0.3f;
            }
        }
    }

    bool TrackGrid10::hasAnySoloTrack() const noexcept
    {
        for (const auto& tr : tracks)
        {
            if (tr.solo)
                return true;
        }
        return false;
    }

    void TrackGrid10::collectMidiForBlock(juce::MidiBuffer& ioMidi,
                                          int numSamples,
                                          double bpm,
                                          double sampleRate,
                                          bool transportRunning)
    {
        if (!transportRunning || numSamples <= 0 || sampleRate <= 1000.0)
            return;

        const double safeBpm = bpm > 20.0 ? bpm : 128.0;
        const double samplesPerStep = (60.0 / safeBpm) * sampleRate * 0.25;
        if (samplesPerStep <= 1.0)
            return;

        const int currentStep = static_cast<int>(static_cast<double>(sampleCursor) / samplesPerStep);
        if (currentStep != lastStepTriggered && (currentStep % 4 == 0))
        {
            lastStepTriggered = currentStep;
            const bool anySolo = hasAnySoloTrack();

            for (const auto& tr : tracks)
            {
                if (!tr.active || tr.muted || (anySolo && !tr.solo))
                    continue;

                if (tr.inputSource == TrackInputSource::BuiltInEngine)
                {
                    const int note = 48 + (tr.trackIndex % 12);
                    ioMidi.addEvent(juce::MidiMessage::noteOn(tr.midiChannel, note, static_cast<juce::uint8>(96)), 0);
                    ioMidi.addEvent(juce::MidiMessage::noteOff(tr.midiChannel, note), juce::jmax(1, numSamples / 2));
                }
            }
        }

        sampleCursor += numSamples;
    }

    const MidiTrackSlot& TrackGrid10::getTrack(int index) const noexcept
    {
        const int safeIdx = juce::jlimit(0, kNumMidiTracks - 1, index);
        return tracks[static_cast<size_t>(safeIdx)];
    }

    MidiTrackSlot& TrackGrid10::getTrackMutable(int index) noexcept
    {
        const int safeIdx = juce::jlimit(0, kNumMidiTracks - 1, index);
        return tracks[static_cast<size_t>(safeIdx)];
    }
} // namespace mbp
