#pragma once

#include <JuceHeader.h>
#include "Spine/CommonTypes.h"
#include "Spine/MasterMonitor.h"
#include "Spine/StudioBus.h"
#include "Soundworks/PadDeck40.h"
#include "Soundworks/TrackGrid10.h"
#include "Soundworks/PhraseSmith.h"

class MadBoyPrakashAudioProcessor : public juce::AudioProcessor
{
public:
    MadBoyPrakashAudioProcessor();
    ~MadBoyPrakashAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    mbp::MasterMonitor& getMasterMonitor() noexcept { return masterMonitor; }
    mbp::StudioBus& getStudioBus() noexcept { return studioBus; }
    mbp::PadDeck40& getPadDeck() noexcept { return padDeck; }
    mbp::TrackGrid10& getTrackGrid() noexcept { return trackGrid; }
    mbp::PhraseSmith& getPhraseSmith() noexcept { return phraseSmith; }

    void exportSingleSet(bool exportWav);

private:
    mbp::MasterMonitor masterMonitor;
    mbp::StudioBus studioBus;
    mbp::PadDeck40 padDeck;
    mbp::TrackGrid10 trackGrid;
    mbp::PhraseSmith phraseSmith;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MadBoyPrakashAudioProcessor)
};
