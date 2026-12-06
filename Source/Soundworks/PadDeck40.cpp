#include "PadDeck40.h"
#include <cmath>

namespace mbp
{
    PadDeck40::PadDeck40()
    {
        initializeDefaultPads();
        selection.selectSingle(0);
    }

    void PadDeck40::initializeDefaultPads()
    {
        const int numSamplesShort = 4410; // ~100ms at 44.1kHz placeholder hit

        for (int i = 0; i < kNumPercussionPads; ++i)
        {
            auto& pad = pads[static_cast<size_t>(i)];
            pad.padIndex = i;
            pad.active = true;
            pad.muted = false;
            pad.solo = false;
            pad.userTrimDb = 0.0f;
            pad.pan = 0.0f;
            pad.playheadSample = -1;
            pad.sampleRate = 44100.0;

            if (i < 10)
            {
                pad.subCategory = PercussionSubCategory::Bass;
                pad.name = "Bass Hit " + juce::String(i + 1);
            }
            else if (i < 22)
            {
                pad.subCategory = PercussionSubCategory::Mid;
                pad.name = "Mid Perc " + juce::String(i - 9);
            }
            else if (i < 32)
            {
                pad.subCategory = PercussionSubCategory::Kids;
                pad.name = "Kids / High " + juce::String(i - 21);
            }
            else
            {
                pad.subCategory = PercussionSubCategory::Jhanjhar;
                pad.name = "Jhanjhar " + juce::String(i - 31);
            }

            const int styleMod = i % 5;
            pad.style = static_cast<PatternStyle>(styleMod);

            pad.sampleData.setSize(2, numSamplesShort, false, true, true);
            for (int s = 0; s < numSamplesShort; ++s)
            {
                const float env = std::exp(-static_cast<float>(s) / 900.0f);
                const float freq = (pad.subCategory == PercussionSubCategory::Bass) ? 72.0f
                               : (pad.subCategory == PercussionSubCategory::Mid) ? 240.0f
                               : (pad.subCategory == PercussionSubCategory::Kids) ? 580.0f
                               : 3400.0f;
                const float phase = juce::MathConstants<float>::twoPi * freq
                                  * (static_cast<float>(s) / 44100.0f);
                const float val = std::sin(phase) * env * 0.25f;
                pad.sampleData.setSample(0, s, val);
                pad.sampleData.setSample(1, s, val);
            }
        }
    }

    void PadDeck40::prepare(double newSampleRate, int samplesPerBlock, StudioBus& busRef)
    {
        sampleRate = newSampleRate > 1000.0 ? newSampleRate : 44100.0;
        blockSize  = juce::jmax(1, samplesPerBlock);
        studioBus  = &busRef;

        for (int i = 0; i < kNumPercussionPads; ++i)
            recalculatePadGain(i);
    }

    void PadDeck40::resetPlayback() noexcept
    {
        cursorSamples = 0;
        for (auto& pad : pads)
            pad.playheadSample = -1;
    }

    void PadDeck40::recalculatePadGain(int padIndex) noexcept
    {
        if (padIndex < 0 || padIndex >= kNumPercussionPads)
            return;

        auto& pad = pads[static_cast<size_t>(padIndex)];
        const float busGain = (studioBus != nullptr)
                                  ? studioBus->computeNormalizedSampleGain(pad.sampleData, pad.subCategory)
                                  : 1.0f;
        const float userGain = StudioBus::dbToGain(pad.userTrimDb);
        pad.computedAutoGain = juce::jlimit(0.05f, 4.0f, busGain * userGain);
    }

    void PadDeck40::triggerPad(int padIndex, float velocity) noexcept
    {
        if (padIndex < 0 || padIndex >= kNumPercussionPads)
            return;

        auto& pad = pads[static_cast<size_t>(padIndex)];
        if (pad.sampleData.getNumSamples() > 0)
        {
            pad.playheadSample = 0;
            pad.computedAutoGain = juce::jlimit(0.05f, 4.0f, pad.computedAutoGain * juce::jlimit(0.1f, 1.5f, velocity));
            recalculatePadGain(padIndex);
        }
    }

    void PadDeck40::triggerSelectedPads(float velocity) noexcept
    {
        for (int idx : selection.selectedIndices)
            triggerPad(idx, velocity);
    }

    void PadDeck40::stopAllPads() noexcept
    {
        for (auto& pad : pads)
            pad.playheadSample = -1;
    }

    void PadDeck40::setStyleFilter(PatternStyle newStyle) noexcept
    {
        currentStyle = newStyle;
    }

    void PadDeck40::setSubCategoryFilter(bool enableFilter, PercussionSubCategory cat) noexcept
    {
        filterBySubCategory = enableFilter;
        activeSubCategory   = cat;
    }

    void PadDeck40::setSoloForSelected(bool soloState) noexcept
    {
        for (int idx : selection.selectedIndices)
        {
            if (idx >= 0 && idx < kNumPercussionPads)
                pads[static_cast<size_t>(idx)].solo = soloState;
        }
    }

    void PadDeck40::setMuteForSelected(bool muteState) noexcept
    {
        for (int idx : selection.selectedIndices)
        {
            if (idx >= 0 && idx < kNumPercussionPads)
                pads[static_cast<size_t>(idx)].muted = muteState;
        }
    }

    void PadDeck40::clearSoloAndMute() noexcept
    {
        for (auto& pad : pads)
        {
            pad.solo = false;
            pad.muted = false;
        }
    }

    bool PadDeck40::hasAnySoloPad() const noexcept
    {
        for (const auto& pad : pads)
        {
            if (pad.solo)
                return true;
        }
        return false;
    }

    void PadDeck40::loadSampleIntoPad(int padIndex,
                                      const juce::AudioBuffer<float>& newBuffer,
                                      double sourceSampleRate,
                                      const juce::String& sampleName)
    {
        if (padIndex < 0 || padIndex >= kNumPercussionPads || newBuffer.getNumSamples() <= 0)
            return;

        auto& pad = pads[static_cast<size_t>(padIndex)];
        pad.sampleData.makeCopyOf(newBuffer);
        pad.sampleRate = sourceSampleRate > 1000.0 ? sourceSampleRate : sampleRate;
        if (sampleName.isNotEmpty())
            pad.name = sampleName;

        recalculatePadGain(padIndex);
    }

    void PadDeck40::buildSingleSetArrangement(double bpm, int bars)
    {
        singleSetEvents.clear();
        const int safeBars = juce::jlimit(1, 32, bars);
        const double safeBpm = bpm > 20.0 ? bpm : 128.0;
        const double secondsPerBeat = 60.0 / safeBpm;
        const double samplesPerBeat = secondsPerBeat * sampleRate;
        const int totalSteps = safeBars * 16;

        const PatternStyle styles[5] = {
            PatternStyle::MainGroove,
            PatternStyle::Drop,
            PatternStyle::Break,
            PatternStyle::Hook,
            PatternStyle::PickupFill
        };

        for (int step = 0; step < totalSteps; ++step)
        {
            const int barIndex = step / 16;
            const PatternStyle barStyle = styles[static_cast<size_t>(barIndex) % 5];
            const int64_t pos = static_cast<int64_t>(step * 0.25 * samplesPerBeat);

            if (step % 4 == 0)
            {
                singleSetEvents.push_back({ 0, pos, 36, 0.95f, barStyle });
            }
            if (step % 8 == 4)
            {
                singleSetEvents.push_back({ 10, pos, 38, 0.85f, barStyle });
            }
            if (step % 2 == 0)
            {
                singleSetEvents.push_back({ 32, pos, 42, 0.70f, barStyle });
            }
            if (barStyle == PatternStyle::PickupFill && step % 16 >= 12)
            {
                singleSetEvents.push_back({ 22, pos, 45, 0.88f, barStyle });
            }
        }
    }

    bool PadDeck40::exportSingleSetWav(const juce::File& targetWavFile, double bpm, int bars) const
    {
        const int safeBars = juce::jlimit(1, 32, bars);
        const double safeBpm = bpm > 20.0 ? bpm : 128.0;
        const double totalSeconds = (safeBars * 4.0) * (60.0 / safeBpm) + 0.5;
        const int totalSamples = juce::jmax(1, static_cast<int>(totalSeconds * sampleRate));

        juce::AudioBuffer<float> renderBuf(2, totalSamples);
        renderBuf.clear();

        for (const auto& ev : singleSetEvents)
        {
            if (ev.padIndex < 0 || ev.padIndex >= kNumPercussionPads)
                continue;

            const auto& pad = pads[static_cast<size_t>(ev.padIndex)];
            const int srcLen = pad.sampleData.getNumSamples();
            const int startPos = static_cast<int>(ev.samplePosition);
            if (srcLen <= 0 || startPos >= totalSamples)
                continue;

            const int copyLen = juce::jmin(srcLen, totalSamples - startPos);
            const float gain = pad.computedAutoGain * ev.velocity;

            for (int ch = 0; ch < 2; ++ch)
            {
                const int srcCh = juce::jmin(ch, pad.sampleData.getNumChannels() - 1);
                renderBuf.addFrom(ch, startPos, pad.sampleData, srcCh, 0, copyLen, gain);
            }
        }

        if (targetWavFile.existsAsFile())
            targetWavFile.deleteFile();

        std::unique_ptr<juce::FileOutputStream> outStream(targetWavFile.createOutputStream());
        if (outStream == nullptr)
            return false;

        juce::WavAudioFormat wavFormat;
        std::unique_ptr<juce::AudioFormatWriter> writer(
            wavFormat.createWriterFor(outStream.get(), sampleRate, 2, 24, {}, 0));

        if (writer == nullptr)
            return false;

        outStream.release();
        return writer->writeFromAudioSampleBuffer(renderBuf, 0, totalSamples);
    }

    bool PadDeck40::exportSingleSetMidi(const juce::File& targetMidFile, double bpm, int bars) const
    {
        const double safeBpm = bpm > 20.0 ? bpm : 128.0;
        const int ticksPerQuarter = 960;
        const double secondsPerTick = (60.0 / safeBpm) / static_cast<double>(ticksPerQuarter);

        juce::MidiMessageSequence seq;
        seq.addEvent(juce::MidiMessage::tempoMetaEvent(static_cast<int>(60000000.0 / safeBpm)), 0.0);

        for (const auto& ev : singleSetEvents)
        {
            const double startSec = static_cast<double>(ev.samplePosition) / sampleRate;
            const double startTick = startSec / secondsPerTick;
            const double endTick = startTick + (ticksPerQuarter * 0.25);
            const juce::uint8 velByte = static_cast<juce::uint8>(juce::jlimit(1, 127, static_cast<int>(ev.velocity * 127.0f)));

            seq.addEvent(juce::MidiMessage::noteOn(10, ev.midiNote, velByte), startTick);
            seq.addEvent(juce::MidiMessage::noteOff(10, ev.midiNote), endTick);
        }

        seq.updateMatchedPairs();

        juce::MidiFile midiFile;
        midiFile.setTicksPerQuarterNote(ticksPerQuarter);
        midiFile.addTrack(seq);

        if (targetMidFile.existsAsFile())
            targetMidFile.deleteFile();

        std::unique_ptr<juce::FileOutputStream> outStream(targetMidFile.createOutputStream());
        if (outStream == nullptr)
            return false;

        return midiFile.writeTo(*outStream);
    }

    void PadDeck40::processAudioBlock(juce::AudioBuffer<float>& outputBuffer,
                                      int numSamples,
                                      double bpm,
                                      bool transportRunning)
    {
        juce::ignoreUnused(bpm);
        const int safeSamples = juce::jmin(numSamples, outputBuffer.getNumSamples());
        if (safeSamples <= 0)
            return;

        if (transportRunning)
            cursorSamples += safeSamples;

        const bool anySolo = hasAnySoloPad();

        for (int i = 0; i < kNumPercussionPads; ++i)
        {
            auto& pad = pads[static_cast<size_t>(i)];
            if (pad.playheadSample < 0)
                continue;

            const int totalSrc = pad.sampleData.getNumSamples();
            if (totalSrc <= 0 || pad.playheadSample >= totalSrc)
            {
                pad.playheadSample = -1;
                continue;
            }

            const bool allowedBySoloMute = (!pad.muted) && (!anySolo || pad.solo);
            const bool allowedBySubCat  = (!filterBySubCategory) || (pad.subCategory == activeSubCategory);

            const int remaining = totalSrc - pad.playheadSample;
            const int stepSamples = juce::jmin(safeSamples, remaining);

            if (allowedBySoloMute && allowedBySubCat)
            {
                if (studioBus != nullptr)
                {
                    studioBus->applyPhaseSafeStereoMix(outputBuffer,
                                                       pad.sampleData,
                                                       pad.playheadSample,
                                                       stepSamples,
                                                       pad.computedAutoGain);
                }
                else
                {
                    for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
                    {
                        const int srcCh = juce::jmin(ch, pad.sampleData.getNumChannels() - 1);
                        outputBuffer.addFrom(ch, 0, pad.sampleData, srcCh, pad.playheadSample, stepSamples, pad.computedAutoGain);
                    }
                }
            }

            pad.playheadSample += stepSamples;
            if (pad.playheadSample >= totalSrc)
                pad.playheadSample = -1;
        }
    }

    const PercussionPadSlot& PadDeck40::getPad(int index) const noexcept
    {
        const int safeIdx = juce::jlimit(0, kNumPercussionPads - 1, index);
        return pads[static_cast<size_t>(safeIdx)];
    }

    PercussionPadSlot& PadDeck40::getPadMutable(int index) noexcept
    {
        const int safeIdx = juce::jlimit(0, kNumPercussionPads - 1, index);
        return pads[static_cast<size_t>(safeIdx)];
    }
} // namespace mbp
