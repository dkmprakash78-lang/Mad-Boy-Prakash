#pragma once

#include "../Spine/CommonTypes.h"
#include "StageLookAndFeel.h"
#include <functional>

namespace mbp
{
    class StageShell : public juce::Component,
                       private juce::Timer
    {
    public:
        using PageChangeCallback = std::function<void(ActiveStagePage)>;
        using TransportCallback  = std::function<void()>;

        StageShell(PageChangeCallback onPageChanged,
                   TransportCallback onToggleMasterPlay,
                   TransportCallback onTogglePushListen)
            : pageChangedCb(std::move(onPageChanged)),
              togglePlayCb(std::move(onToggleMasterPlay)),
              toggleListenCb(std::move(onTogglePushListen))
        {
            titleLabel.setText("MAD-BOY-PRAKASH  |  Prakash Sahu Studio", juce::dontSendNotification);
            titleLabel.setColour(juce::Label::textColourId, StagePalette::textPrimary);
            titleLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
            addAndMakeVisible(titleLabel);

            statusLabel.setText("BPM: 128.0  |  Phase: +1.00", juce::dontSendNotification);
            statusLabel.setColour(juce::Label::textColourId, StagePalette::accentCyan);
            statusLabel.setFont(juce::FontOptions(12.5f));
            addAndMakeVisible(statusLabel);

            backBtn.setButtonText("<- Back");
            backBtn.onClick = [this]() {
                if (pageStack.size() > 1)
                {
                    pageStack.removeLast();
                    notifyCurrentPage();
                }
                else
                {
                    setActivePage(ActiveStagePage::Overview);
                }
            };
            addAndMakeVisible(backBtn);

            masterPlayBtn.setButtonText("Master Play");
            masterPlayBtn.setClickingTogglesState(true);
            masterPlayBtn.onClick = [this]() {
                if (togglePlayCb)
                    togglePlayCb();
            };
            addAndMakeVisible(masterPlayBtn);

            pushListenBtn.setButtonText("Push Listen");
            pushListenBtn.setClickingTogglesState(true);
            pushListenBtn.onClick = [this]() {
                if (toggleListenCb)
                    toggleListenCb();
            };
            addAndMakeVisible(pushListenBtn);

            navButtons[0].setButtonText("Overview");
            navButtons[1].setButtonText("40 Pads");
            navButtons[2].setButtonText("10 Tracks");
            navButtons[3].setButtonText("Phrase Forge");
            navButtons[4].setButtonText("WAV / MIDI");

            const ActiveStagePage pages[5] = {
                ActiveStagePage::Overview,
                ActiveStagePage::Percussion40,
                ActiveStagePage::MidiTracks10,
                ActiveStagePage::PhraseForge,
                ActiveStagePage::ExportAndRouting
            };

            for (int i = 0; i < 5; ++i)
            {
                navButtons[i].setRadioGroupId(1001);
                navButtons[i].setClickingTogglesState(true);
                const ActiveStagePage targetPage = pages[i];
                navButtons[i].onClick = [this, targetPage]() {
                    if (navButtons[static_cast<int>(targetPage)].getToggleState())
                        pushPage(targetPage);
                };
                addAndMakeVisible(navButtons[i]);
            }

            navButtons[0].setToggleState(true, juce::dontSendNotification);
            pageStack.add(ActiveStagePage::Overview);
            startTimerHz(24);
        }

        ~StageShell() override
        {
            stopTimer();
        }

        void updateSnapshot(const TransportSnapshot& snap)
        {
            latestSnapshot = snap;
            masterPlayBtn.setToggleState(snap.isPlaying, juce::dontSendNotification);
            pushListenBtn.setToggleState(snap.isPushListening, juce::dontSendNotification);

            const juce::String phaseStr = juce::String(snap.phaseCorrelation, 2);
            const juce::String bpmStr   = juce::String(snap.bpm, 1);
            statusLabel.setText("BPM: " + bpmStr + "  |  Phase: " + phaseStr, juce::dontSendNotification);
        }

        void setActivePage(ActiveStagePage page)
        {
            pushPage(page);
            syncNavButtons(page);
            notifyCurrentPage();
        }

        void paint(juce::Graphics& g) override
        {
            auto area = getLocalBounds().toFloat();
            g.setColour(StagePalette::panelBg);
            g.fillRect(area);

            const float alpha = 0.25f + 0.75f * smoothAnimProgress;
            g.setColour(StagePalette::accentCyan.withAlpha(alpha));
            g.fillRect(0.0f, getHeight() - 2.0f, getWidth() * smoothAnimProgress, 2.0f);

            g.setColour(StagePalette::borderSubtle);
            g.drawLine(0.0f, static_cast<float>(getHeight()) - 0.5f,
                       static_cast<float>(getWidth()), static_cast<float>(getHeight()) - 0.5f);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced(10, 6);
            auto topRow = area.removeFromTop(30);

            backBtn.setBounds(topRow.removeFromLeft(76));
            topRow.removeFromLeft(8);
            titleLabel.setBounds(topRow.removeFromLeft(310));
            statusLabel.setBounds(topRow.removeFromRight(210));
            topRow.removeFromRight(8);
            pushListenBtn.setBounds(topRow.removeFromRight(106));
            topRow.removeFromRight(6);
            masterPlayBtn.setBounds(topRow.removeFromRight(112));

            area.removeFromTop(6);
            auto navRow = area;
            const int btnWidth = juce::jmax(80, navRow.getWidth() / 5);
            for (int i = 0; i < 5; ++i)
            {
                navButtons[i].setBounds(navRow.removeFromLeft(btnWidth).reduced(2, 0));
            }
        }

    private:
        void timerCallback() override
        {
            smoothAnimProgress += (1.0f - smoothAnimProgress) * 0.28f;
            if (std::abs(1.0f - smoothAnimProgress) < 0.01f)
                smoothAnimProgress = 1.0f;
            repaint();
        }

        void pushPage(ActiveStagePage page)
        {
            if (pageStack.isEmpty() || pageStack.getLast() != page)
                pageStack.add(page);
            smoothAnimProgress = 0.15f;
        }

        void syncNavButtons(ActiveStagePage page)
        {
            for (int i = 0; i < 5; ++i)
                navButtons[i].setToggleState(i == static_cast<int>(page), juce::dontSendNotification);
        }

        void notifyCurrentPage()
        {
            if (pageStack.isEmpty())
                return;
            const ActiveStagePage top = pageStack.getLast();
            syncNavButtons(top);
            if (pageChangedCb)
                pageChangedCb(top);
        }

        PageChangeCallback pageChangedCb;
        TransportCallback togglePlayCb;
        TransportCallback toggleListenCb;

        juce::Label titleLabel;
        juce::Label statusLabel;
        juce::TextButton backBtn;
        juce::TextButton masterPlayBtn;
        juce::TextButton pushListenBtn;
        juce::TextButton navButtons[5];

        juce::Array<ActiveStagePage> pageStack;
        TransportSnapshot latestSnapshot {};
        float smoothAnimProgress = 1.0f;
    };
} // namespace mbp
