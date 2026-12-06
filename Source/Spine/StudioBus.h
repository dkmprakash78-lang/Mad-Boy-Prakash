#pragma once

#include "CommonTypes.h"
#include <cmath>
#include <vector>

namespace mbp
{
    class StudioBus
    {
    public:
        StudioBus() = default;

        void prepare(double newSampleRate, int maxBlockSize)
        {
            sampleRate = newSampleRate > 1000.0 ? newSampleRate : 44100.0;
            scratchBuffer.setSize(2, juce::jmax(1, maxBlockSize), false, true, true);
            reset();
        }

        void reset() noexcept
        {
            scratchBuffer.clear();
            lastPhaseShiftSamples = 0;
        }

        void setAutoGainConfig(const AutoGainConfig& newConfig) noexcept
        {
            autoGainConfig = newConfig;
        }

        const AutoGainConfig& getAutoGainConfig() const noexcept
        {
            return autoGainConfig;
        }

        static float dbToGain(float db) noexcept
        {
            return std::pow(10.0f, db * 0.05f);
        }

        float getCategoryTrimGain(PercussionSubCategory cat) const noexcept
        {
            if (!autoGainConfig.enabled)
                return 1.0f;

            switch (cat)
            {
                case PercussionSubCategory::Bass:     return dbToGain(autoGainConfig.bassTrimDb);
                case PercussionSubCategory::Mid:      return dbToGain(autoGainConfig.midTrimDb);
                case PercussionSubCategory::Kids:     return dbToGain(autoGainConfig.kidsTrimDb);
                case PercussionSubCategory::Jhanjhar: return dbToGain(autoGainConfig.jhanjharTrimDb);
                default:                              return 1.0f;
            }
        }

        float computeNormalizedSampleGain(const juce::AudioBuffer<float>& sampleBuffer,
                                          PercussionSubCategory cat) const noexcept
        {
            const float catGain = getCategoryTrimGain(cat);
            if (!autoGainConfig.enabled)
                return catGain;

            const int numChannels = sampleBuffer.getNumChannels();
            const int numSamples  = sampleBuffer.getNumSamples();
            if (numChannels <= 0 || numSamples <= 0)
                return catGain;

            float peak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                peak = juce::jmax(peak, sampleBuffer.getMagnitude(ch, 0, numSamples));

            if (peak <= 1.0e-6f)
                return catGain;

            const float targetLinear = dbToGain(autoGainConfig.targetPeakDb);
            const float normGain = juce::jlimit(0.125f, 4.0f, targetLinear / peak);
            return normGain * catGain;
        }

        void applyPhaseSafeStereoMix(juce::AudioBuffer<float>& destination,
                                     const juce::AudioBuffer<float>& source,
                                     int startSample,
                                     int numSamples,
                                     float gain) noexcept
        {
            const int dstCh = destination.getNumChannels();
            const int srcCh = source.getNumChannels();
            const int totalSrc = source.getNumSamples();

            if (dstCh <= 0 || srcCh <= 0 || totalSrc <= 0 || numSamples <= 0)
                return;

            const int safeSamples = juce::jmin(numSamples, totalSrc - startSample);
            if (safeSamples <= 0)
                return;

            if (dstCh == 1 || srcCh == 1)
            {
                const int readCh = juce::jmin(srcCh - 1, 0);
                destination.addFrom(0, startSample, source, readCh, startSample, safeSamples, gain);
                return;
            }

            const auto* srcL = source.getReadPointer(0, startSample);
            const auto* srcR = source.getReadPointer(1, startSample);

            double dotNormal = 0.0;
            double dotInverted = 0.0;

            for (int i = 0; i < safeSamples; ++i)
            {
                const double l = static_cast<double>(srcL[i]);
                const double r = static_cast<double>(srcR[i]);
                dotNormal   += l * r;
                dotInverted += l * (-r);
            }

            float rightSign = 1.0f;
            if (autoGainConfig.autoPhaseAlign && dotInverted > dotNormal * 1.15 && dotNormal < 0.0)
            {
                rightSign = -1.0f;
                ++lastPhaseShiftSamples;
            }

            auto* dstL = destination.getWritePointer(0, startSample);
            auto* dstR = destination.getWritePointer(1, startSample);

            for (int i = 0; i < safeSamples; ++i)
            {
                dstL[i] += srcL[i] * gain;
                dstR[i] += (srcR[i] * rightSign) * gain;
            }
        }

        int getPhaseCorrectionCount() const noexcept
        {
            return lastPhaseShiftSamples;
        }

    private:
        double sampleRate = 44100.0;
        AutoGainConfig autoGainConfig {};
        juce::AudioBuffer<float> scratchBuffer;
        int lastPhaseShiftSamples = 0;
    };
} // namespace mbp
