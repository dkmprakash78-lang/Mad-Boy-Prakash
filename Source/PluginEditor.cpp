#include "PluginProcessor.h"
#include "PluginEditor.h"

MadBoyPrakashAudioProcessorEditor::MadBoyPrakashAudioProcessorEditor(MadBoyPrakashAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      stageShell(
          [this](mbp::ActiveStagePage page) { stagePages.setPage(page); },
          [this]() { audioProcessor.getMasterMonitor().toggleMasterPlay(); },
          [this]() {
              auto& mon = audioProcessor.getMasterMonitor();
              mon.setPushListenActive(!mon.isPushListenActive());
          }),
      stagePages(
          audioProcessor.getPadDeck(),
          audioProcessor.getTrackGrid(),
          audioProcessor.getPhraseSmith(),
          [this](bool exportWav) { audioProcessor.exportSingleSet(exportWav); })
{
    setLookAndFeel(&stageLookAndFeel);
    setSize(940, 600);
    setResizable(true, true);
    setResizeLimits(760, 480, 1920, 1200);

    addAndMakeVisible(stageShell);
    addAndMakeVisible(stagePages);
    startTimerHz(30);
}

MadBoyPrakashAudioProcessorEditor::~MadBoyPrakashAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void MadBoyPrakashAudioProcessorEditor::timerCallback()
{
    stageShell.updateSnapshot(audioProcessor.getMasterMonitor().getSnapshot());
}

void MadBoyPrakashAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(mbp::StagePalette::canvasBg);
}

void MadBoyPrakashAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    stageShell.setBounds(area.removeFromTop(78));
    stagePages.setBounds(area);
}
