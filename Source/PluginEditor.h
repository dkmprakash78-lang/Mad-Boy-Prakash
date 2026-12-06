#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Stagecraft/StageLookAndFeel.h"
#include "Stagecraft/StageShell.h"
#include "Stagecraft/StagePages.h"

class MadBoyPrakashAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit MadBoyPrakashAudioProcessorEditor(MadBoyPrakashAudioProcessor&);
    ~MadBoyPrakashAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MadBoyPrakashAudioProcessor& audioProcessor;
    mbp::StageLookAndFeel stageLookAndFeel;
    mbp::StageShell stageShell;
    mbp::StagePages stagePages;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MadBoyPrakashAudioProcessorEditor)
};
