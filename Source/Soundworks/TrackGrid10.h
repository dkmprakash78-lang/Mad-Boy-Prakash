#pragma once

#include "../Spine/CommonTypes.h"
#include <array>

namespace mbp
{
    struct MidiTrackSlot
    {
        int trackIndex = 0;
        juce::String name;
        TrackInputSource inputSource = TrackInputSource::BuiltInEngine;
        int midiChannel = 1;
        float gainDb = 0.0f;
        float pan = 0.0f;
        bool muted = false;
        bool solo = false;
        bool active = true;
    };

    class TrackGrid10
    {
    public:
        TrackGrid10();

        void resetTracks();
        void setTrackInputSource(int trackIndex, TrackInputSource source) noexcept;
        void setSelectedTracksInputSource(TrackInputSource source) noexcept;

        void setSoloForSelected(bool soloState) noexcept;
        void setMuteForSelected(bool muteState) noexcept;
        void clearAllTracks() noexcept;
        void randomizeSelectedTracks(uint32_t seed = 42u) noexcept;

        void collectMidiForBlock(juce::MidiBuffer& ioMidi,
                                int numSamples,
                                double bpm,
                                double sampleRate,
                                bool transportRunning);

        MultiSelectionState& getSelection() noexcept { return selection; }
        const MultiSelectionState& getSelection() const noexcept { return selection; }
        const MidiTrackSlot& getTrack(int index) const noexcept;
        MidiTrackSlot& getTrackMutable(int index) noexcept;

    private:
        bool hasAnySoloTrack() const noexcept;

        std::array<MidiTrackSlot, kNumMidiTracks> tracks;
        MultiSelectionState selection;
        int64_t sampleCursor = 0;
        int lastStepTriggered = -1;
    };
} // namespace mbp
