#pragma once

#include "../Spine/CommonTypes.h"
#include "../Soundworks/PadDeck40.h"
#include "../Soundworks/TrackGrid10.h"
#include "../Soundworks/PhraseSmith.h"
#include "StageLookAndFeel.h"
#include <array>
#include <functional>

namespace mbp
{
    class StagePages : public juce::Component
    {
    public:
        using ExportActionCallback = std::function<void(bool exportWav)>;

        StagePages(PadDeck40& padDeckRef,
                   TrackGrid10& trackGridRef,
                   PhraseSmith& phraseSmithRef,
                   ExportActionCallback onExportAction)
            : padDeck(padDeckRef),
              trackGrid(trackGridRef),
              phraseSmith(phraseSmithRef),
              exportCb(std::move(onExportAction))
        {
            setupOverviewPage();
            setupPadsPage();
            setupTracksPage();
            setupPhrasePage();
            setupExportPage();
            setPage(ActiveStagePage::Overview);
        }

        void setPage(ActiveStagePage page)
        {
            currentPage = page;
            overviewPanel.setVisible(page == ActiveStagePage::Overview);
            padsPanel.setVisible(page == ActiveStagePage::Percussion40);
            tracksPanel.setVisible(page == ActiveStagePage::MidiTracks10);
            phrasePanel.setVisible(page == ActiveStagePage::PhraseForge);
            exportPanel.setVisible(page == ActiveStagePage::ExportAndRouting);
            resized();
            repaint();
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(StagePalette::canvasBg);
        }

        void resized() override
        {
            auto bounds = getLocalBounds().reduced(10);
            overviewPanel.setBounds(bounds);
            padsPanel.setBounds(bounds);
            tracksPanel.setBounds(bounds);
            phrasePanel.setBounds(bounds);
            exportPanel.setBounds(bounds);

            if (currentPage == ActiveStagePage::Overview)
                layoutOverview();
            else if (currentPage == ActiveStagePage::Percussion40)
                layoutPads();
            else if (currentPage == ActiveStagePage::MidiTracks10)
                layoutTracks();
            else if (currentPage == ActiveStagePage::PhraseForge)
                layoutPhrase();
            else if (currentPage == ActiveStagePage::ExportAndRouting)
                layoutExport();
        }

    private:
        void setupOverviewPage()
        {
            overviewInfo.setText(
                "Mad-Boy-Prakash Studio Hub\n"
                "- 40 Percussion Pads (Bass, Mid, Kids, Jhanjhar | Main, Drop, Break, Hook, Pickup)\n"
                "- 10 MIDI Tracks (Multi-Input Routing, Solo/Mute, Randomize, Clear All)\n"
                "- Auto Studio Gain Balance, Phase Safety & Single-Set WAV / MIDI Export",
                juce::dontSendNotification);
            overviewInfo.setColour(juce::Label::textColourId, StagePalette::textPrimary);
            overviewInfo.setJustificationType(juce::Justification::topLeft);
            overviewPanel.addAndMakeVisible(overviewInfo);

            swingKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            swingKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
            swingKnob.setRange(0.0, 100.0, 0.5);
            swingKnob.setValue(50.0);
            swingKnob.setDoubleClickReturnValue(true, 50.0);
            overviewPanel.addAndMakeVisible(swingKnob);

            swingLabel.setText("Groove Feel %", juce::dontSendNotification);
            swingLabel.setColour(juce::Label::textColourId, StagePalette::textMuted);
            swingLabel.setJustificationType(juce::Justification::centred);
            overviewPanel.addAndMakeVisible(swingLabel);

            addAndMakeVisible(overviewPanel);
        }

        void layoutOverview()
        {
            auto r = overviewPanel.getLocalBounds().reduced(12);
            auto knobArea = r.removeFromRight(150);
            swingLabel.setBounds(knobArea.removeFromTop(24));
            swingKnob.setBounds(knobArea.removeFromTop(140));
            overviewInfo.setBounds(r);
        }

        void setupPadsPage()
        {
            triggerSelBtn.setButtonText("Trigger Selected");
            triggerSelBtn.onClick = [this]() { padDeck.triggerSelectedPads(1.0f); };
            padsPanel.addAndMakeVisible(triggerSelBtn);

            soloSelBtn.setButtonText("Solo Selected");
            soloSelBtn.onClick = [this]() { padDeck.setSoloForSelected(true); };
            padsPanel.addAndMakeVisible(soloSelBtn);

            muteSelBtn.setButtonText("Mute Selected");
            muteSelBtn.onClick = [this]() { padDeck.setMuteForSelected(true); };
            padsPanel.addAndMakeVisible(muteSelBtn);

            clearPadFlagsBtn.setButtonText("Clear Solo/Mute");
            clearPadFlagsBtn.onClick = [this]() { padDeck.clearSoloAndMute(); };
            padsPanel.addAndMakeVisible(clearPadFlagsBtn);

            for (int i = 0; i < kNumPercussionPads; ++i)
            {
                auto& btn = padButtons[static_cast<size_t>(i)];
                btn.setButtonText("P" + juce::String(i + 1) + "\n" + padDeck.getPad(i).name);
                btn.onClick = [this, i]() {
                    const auto mods = juce::ModifierKeys::currentModifiers;
                    auto& sel = padDeck.getSelection();
                    if (mods.isShiftDown() && sel.anchorIndex >= 0)
                        sel.selectRange(sel.anchorIndex, i);
                    else if (mods.isCommandDown() || mods.isCtrlDown())
                        sel.toggle(i);
                    else
                        sel.selectSingle(i);

                    padDeck.triggerPad(i, 1.0f);
                    refreshPadSelectionStates();
                };
                padsPanel.addAndMakeVisible(btn);
            }

            refreshPadSelectionStates();
            addAndMakeVisible(padsPanel);
        }

        void refreshPadSelectionStates()
        {
            const auto& sel = padDeck.getSelection();
            for (int i = 0; i < kNumPercussionPads; ++i)
                padButtons[static_cast<size_t>(i)].setToggleState(sel.isSelected(i), juce::dontSendNotification);
        }

        void layoutPads()
        {
            auto r = padsPanel.getLocalBounds().reduced(6);
            auto topBar = r.removeFromTop(32);
            const int ctrlW = juce::jmax(90, topBar.getWidth() / 4);
            triggerSelBtn.setBounds(topBar.removeFromLeft(ctrlW).reduced(2, 0));
            soloSelBtn.setBounds(topBar.removeFromLeft(ctrlW).reduced(2, 0));
            muteSelBtn.setBounds(topBar.removeFromLeft(ctrlW).reduced(2, 0));
            clearPadFlagsBtn.setBounds(topBar.removeFromLeft(ctrlW).reduced(2, 0));

            r.removeFromTop(6);
            const int cols = 8;
            const int rows = 5;
            const int cellW = juce::jmax(40, r.getWidth() / cols);
            const int cellH = juce::jmax(34, r.getHeight() / rows);

            for (int row = 0; row < rows; ++row)
            {
                auto rowArea = r.removeFromTop(cellH);
                for (int col = 0; col < cols; ++col)
                {
                    const int idx = row * cols + col;
                    if (idx < kNumPercussionPads)
                        padButtons[static_cast<size_t>(idx)].setBounds(rowArea.removeFromLeft(cellW).reduced(2));
                }
            }
        }

        void setupTracksPage()
        {
            inputModeBox.addItem("Built-in Engine", 1);
            inputModeBox.addItem("MIDI Note Input", 2);
            inputModeBox.addItem("Host / DAW Routing", 3);
            inputModeBox.addItem("Phrase Generator", 4);
            inputModeBox.setSelectedId(1, juce::dontSendNotification);
            inputModeBox.onChange = [this]() {
                const int id = inputModeBox.getSelectedId();
                const TrackInputSource src = (id == 1) ? TrackInputSource::BuiltInEngine
                                           : (id == 2) ? TrackInputSource::MidiNoteInput
                                           : (id == 3) ? TrackInputSource::HostDAWRouting
                                                       : TrackInputSource::PhraseGenerator;
                trackGrid.setSelectedTracksInputSource(src);
            };
            tracksPanel.addAndMakeVisible(inputModeBox);

            randomizeTracksBtn.setButtonText("Randomize Selected");
            randomizeTracksBtn.onClick = [this]() { trackGrid.randomizeSelectedTracks(2026u); };
            tracksPanel.addAndMakeVisible(randomizeTracksBtn);

            clearTracksBtn.setButtonText("Clear All");
            clearTracksBtn.onClick = [this]() { trackGrid.clearAllTracks(); };
            tracksPanel.addAndMakeVisible(clearTracksBtn);

            for (int i = 0; i < kNumMidiTracks; ++i)
            {
                auto& btn = trackButtons[static_cast<size_t>(i)];
                btn.setButtonText("T" + juce::String(i + 1) + " - " + trackGrid.getTrack(i).name);
                btn.onClick = [this, i]() {
                    const auto mods = juce::ModifierKeys::currentModifiers;
                    auto& sel = trackGrid.getSelection();
                    if (mods.isShiftDown() && sel.anchorIndex >= 0)
                        sel.selectRange(sel.anchorIndex, i);
                    else if (mods.isCommandDown() || mods.isCtrlDown())
                        sel.toggle(i);
                    else
                        sel.selectSingle(i);

                    refreshTrackSelectionStates();
                };
                tracksPanel.addAndMakeVisible(btn);
            }

            refreshTrackSelectionStates();
            addAndMakeVisible(tracksPanel);
        }

        void refreshTrackSelectionStates()
        {
            const auto& sel = trackGrid.getSelection();
            for (int i = 0; i < kNumMidiTracks; ++i)
                trackButtons[static_cast<size_t>(i)].setToggleState(sel.isSelected(i), juce::dontSendNotification);
        }

        void layoutTracks()
        {
            auto r = tracksPanel.getLocalBounds().reduced(8);
            auto topBar = r.removeFromTop(34);
            inputModeBox.setBounds(topBar.removeFromLeft(220).reduced(2, 0));
            topBar.removeFromLeft(8);
            randomizeTracksBtn.setBounds(topBar.removeFromLeft(160).reduced(2, 0));
            topBar.removeFromLeft(8);
            clearTracksBtn.setBounds(topBar.removeFromLeft(120).reduced(2, 0));

            r.removeFromTop(10);
            const int rowH = juce::jmax(28, r.getHeight() / kNumMidiTracks);
            for (int i = 0; i < kNumMidiTracks; ++i)
                trackButtons[static_cast<size_t>(i)].setBounds(r.removeFromTop(rowH).reduced(2));
        }

        void setupPhrasePage()
        {
            genPhraseBtn.setButtonText("Generate Scale Hook");
            genPhraseBtn.onClick = [this]() {
                const auto notes = phraseSmith.generateScaleNotes(777u);
                phraseSummary.setText("Generated " + juce::String(static_cast<int>(notes.size()))
                                      + " steps for Hook / Phrase Forge.",
                                      juce::dontSendNotification);
            };
            phrasePanel.addAndMakeVisible(genPhraseBtn);

            phraseSummary.setText("Phrase Forge ready (Scale, Range, Density & Direction).",
                                  juce::dontSendNotification);
            phraseSummary.setColour(juce::Label::textColourId, StagePalette::textPrimary);
            phrasePanel.addAndMakeVisible(phraseSummary);

            addAndMakeVisible(phrasePanel);
        }

        void layoutPhrase()
        {
            auto r = phrasePanel.getLocalBounds().reduced(12);
            genPhraseBtn.setBounds(r.removeFromTop(36).removeFromLeft(200));
            r.removeFromTop(12);
            phraseSummary.setBounds(r.removeFromTop(32));
        }

        void setupExportPage()
        {
            exportWavBtn.setButtonText("Export Single-Set WAV");
            exportWavBtn.onClick = [this]() {
                if (exportCb)
                    exportCb(true);
            };
            exportPanel.addAndMakeVisible(exportWavBtn);

            exportMidBtn.setButtonText("Export Single-Set MIDI");
            exportMidBtn.onClick = [this]() {
                if (exportCb)
                    exportCb(false);
            };
            exportPanel.addAndMakeVisible(exportMidBtn);

            exportStatus.setText("Single-Set arrangement exports 24-bit WAV or Standard .mid file.",
                                 juce::dontSendNotification);
            exportStatus.setColour(juce::Label::textColourId, StagePalette::textMuted);
            exportPanel.addAndMakeVisible(exportStatus);

            addAndMakeVisible(exportPanel);
        }

        void layoutExport()
        {
            auto r = exportPanel.getLocalBounds().reduced(12);
            auto row = r.removeFromTop(38);
            exportWavBtn.setBounds(row.removeFromLeft(200).reduced(2, 0));
            row.removeFromLeft(10);
            exportMidBtn.setBounds(row.removeFromLeft(200).reduced(2, 0));
            r.removeFromTop(14);
            exportStatus.setBounds(r.removeFromTop(30));
        }

        PadDeck40& padDeck;
        TrackGrid10& trackGrid;
        PhraseSmith& phraseSmith;
        ExportActionCallback exportCb;

        ActiveStagePage currentPage = ActiveStagePage::Overview;

        juce::Component overviewPanel;
        juce::Label overviewInfo;
        juce::Slider swingKnob;
        juce::Label swingLabel;

        juce::Component padsPanel;
        juce::TextButton triggerSelBtn;
        juce::TextButton soloSelBtn;
        juce::TextButton muteSelBtn;
        juce::TextButton clearPadFlagsBtn;
        std::array<juce::TextButton, kNumPercussionPads> padButtons;

        juce::Component tracksPanel;
        juce::ComboBox inputModeBox;
        juce::TextButton randomizeTracksBtn;
        juce::TextButton clearTracksBtn;
        std::array<juce::TextButton, kNumMidiTracks> trackButtons;

        juce::Component phrasePanel;
        juce::TextButton genPhraseBtn;
        juce::Label phraseSummary;

        juce::Component exportPanel;
        juce::TextButton exportWavBtn;
        juce::TextButton exportMidBtn;
        juce::Label exportStatus;
    };
} // namespace mbp
