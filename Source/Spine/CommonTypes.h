#pragma once

#include <JuceHeader.h>
#include <array>
#include <cstdint>

namespace mbp
{
    inline constexpr int kNumPercussionPads = 40;
    inline constexpr int kNumMidiTracks     = 10;
    inline constexpr int kNumQuickSlots     = 8;

    enum class PercussionSubCategory : int
    {
        Bass = 0,
        Mid,
        Kids,
        Jhanjhar
    };

    enum class PatternStyle : int
    {
        MainGroove = 0,
        Drop,
        Break,
        Hook,
        PickupFill
    };

    enum class TrackInputSource : int
    {
        BuiltInEngine = 0,
        MidiNoteInput,
        HostDAWRouting,
        PhraseGenerator
    };

    enum class ActiveStagePage : int
    {
        Overview = 0,
        Percussion40,
        MidiTracks10,
        PhraseForge,
        ExportAndRouting
    };

    struct AutoGainConfig
    {
        bool enabled = true;
        float targetPeakDb = -6.0f;
        float bassTrimDb = -1.5f;
        float midTrimDb = 0.0f;
        float kidsTrimDb = 0.0f;
        float jhanjharTrimDb = -1.0f;
        float phaseCorrelationThreshold = 0.15f;
        bool autoPhaseAlign = true;
    };

    struct MultiSelectionState
    {
        juce::Array<int> selectedIndices;
        int anchorIndex = -1;

        void clear()
        {
            selectedIndices.clear();
            anchorIndex = -1;
        }

        void selectSingle(int index)
        {
            selectedIndices.clear();
            selectedIndices.add(index);
            anchorIndex = index;
        }

        void toggle(int index)
        {
            if (selectedIndices.contains(index))
                selectedIndices.removeFirstMatchingValue(index);
            else
                selectedIndices.add(index);

            anchorIndex = index;
        }

        void selectRange(int startIndex, int endIndex)
        {
            const int low = juce::jmin(startIndex, endIndex);
            const int high = juce::jmax(startIndex, endIndex);

            for (int i = low; i <= high; ++i)
            {
                if (!selectedIndices.contains(i))
                    selectedIndices.add(i);
            }

            anchorIndex = endIndex;
        }

        bool isSelected(int index) const noexcept
        {
            return selectedIndices.contains(index);
        }
    };

    struct TransportSnapshot
    {
        bool isPlaying = false;
        bool isPushListening = false;
        bool followHostTransport = true;
        double bpm = 128.0;
        double sampleRate = 44100.0;
        int64_t totalSamplesProcessed = 0;
        float masterPeakLinear = 0.0f;
        float phaseCorrelation = 1.0f;
    };

    inline const char* toCategoryLabel(PercussionSubCategory cat) noexcept
    {
        switch (cat)
        {
            case PercussionSubCategory::Bass:     return "Bass";
            case PercussionSubCategory::Mid:      return "Mid";
            case PercussionSubCategory::Kids:     return "Kids";
            case PercussionSubCategory::Jhanjhar: return "Jhanjhar";
            default:                              return "Mid";
        }
    }

    inline const char* toStyleLabel(PatternStyle style) noexcept
    {
        switch (style)
        {
            case PatternStyle::MainGroove: return "Main / Groove";
            case PatternStyle::Drop:       return "Drop";
            case PatternStyle::Break:      return "Break";
            case PatternStyle::Hook:       return "Hook";
            case PatternStyle::PickupFill: return "Pickup / Fill";
            default:                       return "Main / Groove";
        }
    }

    inline const char* toInputSourceLabel(TrackInputSource src) noexcept
    {
        switch (src)
        {
            case TrackInputSource::BuiltInEngine:   return "Built-in Engine";
            case TrackInputSource::MidiNoteInput:   return "MIDI Note Input";
            case TrackInputSource::HostDAWRouting:  return "Host / DAW Routing";
            case TrackInputSource::PhraseGenerator: return "Phrase Generator";
            default:                                return "Built-in Engine";
        }
    }
} // namespace mbp
