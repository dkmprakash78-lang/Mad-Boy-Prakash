#pragma once

#include "CommonTypes.h"
#include <atomic>
#include <cmath>

namespace mbp
{
    class MasterMonitor
    {
    public:
        MasterMonitor() = default;

        void prepare(double newSampleRate, double defaultBpm = 128.0) noexcept
        {
            sampleRate.store(newSampleRate > 1000.0 ? newSampleRate : 44100.0);
            bpm.store(defaultBpm > 20.0 ? defaultBpm : 128.0);
            sampleCounter.store(0);
            peakHoldLinear.store(0.0f);
            phaseCorrelation.store(1.0f);
        }

        void reset() noexcept
        {
            sampleCounter.store(0);
            peakHoldLinear.store(0.0f);
            phaseCorrelation.store(1.0f);
        }

        void setFollowHostTransport(bool shouldFollow) noexcept
        {
            followHost.store(shouldFollow);
        }

        bool isFollowingHostTransport() const noexcept
        {
            return followHost.load();
        }

        void setBpm(double newBpm) noexcept
        {
            if (newBpm > 20.0 && newBpm < 400.0)
                bpm.store(newBpm);
        }

        double getBpm() const noexcept
        {
            return bpm.load();
        }

        void setMasterPlaying(bool shouldPlay) noexcept
        {
            masterPlay.store(shouldPlay);
        }

        bool isMasterPlaying() const noexcept
        {
            return masterPlay.load();
        }

        void toggleMasterPlay() noexcept
        {
            masterPlay.store(!masterPlay.load());
        }

        void setPushListenActive(bool active) noexcept
        {
            pushListen.store(active);
        }

        bool isPushListenActive() const noexcept
        {
            return pushListen.load();
        }

        void syncWithHost(bool hostIsPlaying, double hostBpm) noexcept
        {
            if (hostBpm > 20.0 && hostBpm < 400.0)
                bpm.store(hostBpm);

            if (followHost.load())
                masterPlay.store(hostIsPlaying);
        }

        void measureAudioBlock(const juce::AudioBuffer<float>& buffer) noexcept
        {
            const int numChannels = buffer.getNumChannels();
            const int numSamples  = buffer.getNumSamples();

            if (numChannels <= 0 || numSamples <= 0)
                return;

            float blockPeak = 0.0f;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float mag = buffer.getMagnitude(ch, 0, numSamples);
                if (mag > blockPeak)
                    blockPeak = mag;
            }

            const float prevPeak = peakHoldLinear.load();
            const float decayedPeak = prevPeak * 0.92f;
            peakHoldLinear.store(juce::jmax(blockPeak, decayedPeak));

            if (numChannels >= 2)
            {
                const auto* left  = buffer.getReadPointer(0);
                const auto* right = buffer.getReadPointer(1);

                double sumLR = 0.0;
                double sumL2 = 0.0;
                double sumR2 = 0.0;

                for (int i = 0; i < numSamples; ++i)
                {
                    const double l = static_cast<double>(left[i]);
                    const double r = static_cast<double>(right[i]);
                    sumLR += l * r;
                    sumL2 += l * l;
                    sumR2 += r * r;
                }

                const double denom = std::sqrt(sumL2 * sumR2);
                if (denom > 1.0e-12)
                {
                    const float corr = juce::jlimit(-1.0f, 1.0f, static_cast<float>(sumLR / denom));
                    phaseCorrelation.store(corr);
                }
                else
                {
                    phaseCorrelation.store(1.0f);
                }
            }
            else
            {
                phaseCorrelation.store(1.0f);
            }

            const int64_t advance = (masterPlay.load() || pushListen.load())
                                      ? static_cast<int64_t>(numSamples)
                                      : 0;
            sampleCounter.fetch_add(advance);
        }

        TransportSnapshot getSnapshot() const noexcept
        {
            TransportSnapshot snap;
            snap.isPlaying           = masterPlay.load();
            snap.isPushListening     = pushListen.load();
            snap.followHostTransport = followHost.load();
            snap.bpm                 = bpm.load();
            snap.sampleRate          = sampleRate.load();
            snap.totalSamplesProcessed = sampleCounter.load();
            snap.masterPeakLinear    = peakHoldLinear.load();
            snap.phaseCorrelation    = phaseCorrelation.load();
            return snap;
        }

    private:
        std::atomic<double> sampleRate { 44100.0 };
        std::atomic<double> bpm { 128.0 };
        std::atomic<int64_t> sampleCounter { 0 };
        std::atomic<float> peakHoldLinear { 0.0f };
        std::atomic<float> phaseCorrelation { 1.0f };
        std::atomic<bool> masterPlay { false };
        std::atomic<bool> pushListen { false };
        std::atomic<bool> followHost { true };
    };
} // namespace mbp
