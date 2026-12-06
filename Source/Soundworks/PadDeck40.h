#pragma once

#include "../Spine/CommonTypes.h"
#include "../Spine/StudioBus.h"
#include <array>
#include <vector>

namespace mbp
{
    struct PercussionPadSlot
    {
        int padIndex = 0;
        juce::String name;
        PercussionSubCategory subCategory = PercussionSubCategory::Mid;
        PatternStyle style = PatternStyle::MainGroove;
        float userTrimDb = 0.0f;
        float pan = 0.0f;
        bool muted = false;
        bool solo = false;
        bool active = true;
        juce::AudioBuffer<float> sampleData;
        double sampleRate = 44100.0;
        int playheadSample = -1;
        float computedAutoGain = 1.0f;
    };

    class PadDeck40
    {
    public:
        PadDeck40();

        void prepare(double newSampleRate, int samplesPerBlock, StudioBus& busRef);
        void resetPlayback() noexcept;

        void triggerPad(int padIndex, float velocity = 1.0f) noexcept;
        void triggerSelectedPads(float velocity = 1.0f) noexcept;
        void stopAllPads() noexcept;

        void setStyleFilter(PatternStyle newStyle) noexcept;
        PatternStyle getStyleFilter() const noexcept { return currentStyle; }

        void setSubCategoryFilter(bool enableFilter, PercussionSubCategory cat) noexcept;
        bool isSubCategoryFilterEnabled() const noexcept { return filterBySubCategory; }
        PercussionSubCategory getSubCategoryFilter() const noexcept { return activeSubCategory; }

        void setSoloForSelected(bool soloState) noexcept;
        void setMuteForSelected(bool muteState) noexcept;
        void clearSoloAndMute() noexcept;

        void loadSampleIntoPad(int padIndex,
                               const juce::AudioBuffer<float>& newBuffer,
                               double sourceSampleRate,
                               const juce::String& sampleName);

        void buildSingleSetArrangement(double bpm, int bars = 4);
        bool exportSingleSetWav(const juce::File& targetWavFile, double bpm, int bars = 4) const;
        bool exportSingleSetMidi(const juce::File& targetMidFile, double bpm, int bars = 4) const;

        void processAudioBlock(juce::AudioBuffer<float>& outputBuffer,
                               int numSamples,
                               double bpm,
                               bool transportRunning);

        MultiSelectionState& getSelection() noexcept { return selection; }
        const MultiSelectionState& getSelection() const noexcept { return selection; }
        const PercussionPadSlot& getPad(int index) const noexcept;
        PercussionPadSlot& getPadMutable(int index) noexcept;

    private:
        struct ScheduledHit
        {
            int padIndex = 0;
            int64_t samplePosition = 0;
            int midiNote = 36;
            float velocity = 0.85f;
            PatternStyle style = PatternStyle::MainGroove;
        };

        void initializeDefaultPads();
        void recalculatePadGain(int padIndex) noexcept;
        bool hasAnySoloPad() const noexcept;

        StudioBus* studioBus = nullptr;
        double sampleRate = 44100.0;
        int blockSize = 512;
        int64_t cursorSamples = 0;

        PatternStyle currentStyle = PatternStyle::MainGroove;
        bool filterBySubCategory = false;
        PercussionSubCategory activeSubCategory = PercussionSubCategory::Mid;

        MultiSelectionState selection;
        std::array<PercussionPadSlot, kNumPercussionPads> pads;
        std::vector<ScheduledHit> singleSetEvents;
    };
} // namespace mbp
