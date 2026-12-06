#pragma once

#include "../Spine/CommonTypes.h"
#include <vector>

namespace mbp
{
    enum class PhraseDirection : int
    {
        Ascending = 0,
        Descending,
        Wave,
        CallAndResponse
    };

    struct PhraseSettings
    {
        int rootMidiNote = 60;
        int minNoteRange = 48;
        int maxNoteRange = 76;
        float density = 0.65f;
        PhraseDirection direction = PhraseDirection::Wave;
        PatternStyle targetStyle = PatternStyle::Hook;
    };

    class PhraseSmith
    {
    public:
        PhraseSmith() = default;

        void setSettings(const PhraseSettings& newSettings) noexcept
        {
            settings = newSettings;
        }

        const PhraseSettings& getSettings() const noexcept
        {
            return settings;
        }

        std::vector<int> generateScaleNotes(uint32_t seed = 101u) const
        {
            juce::Random rng(static_cast<juce::int64>(seed));
            const int majorScaleIntervals[7] = { 0, 2, 4, 5, 7, 9, 11 };

            const int low  = juce::jmin(settings.minNoteRange, settings.maxNoteRange);
            const int high = juce::jmax(settings.minNoteRange, settings.maxNoteRange);
            const int totalSteps = 16;

            std::vector<int> notes;
            notes.reserve(static_cast<size_t>(totalSteps));

            for (int step = 0; step < totalSteps; ++step)
            {
                if (rng.nextFloat() > juce::jlimit(0.05f, 1.0f, settings.density))
                {
                    notes.push_back(-1); // Rest
                    continue;
                }

                int degree = step % 7;
                if (settings.direction == PhraseDirection::Descending)
                    degree = 6 - (step % 7);
                else if (settings.direction == PhraseDirection::Wave)
                    degree = (step / 4) % 2 == 0 ? (step % 7) : (6 - (step % 7));
                else if (settings.direction == PhraseDirection::CallAndResponse)
                    degree = (step < 8) ? (step % 5) : ((step + 2) % 7);

                const int octaveShift = (rng.nextInt(3) - 1) * 12;
                const int rawNote = settings.rootMidiNote + majorScaleIntervals[degree] + octaveShift;
                notes.push_back(juce::jlimit(low, high, rawNote));
            }

            return notes;
        }

    private:
        PhraseSettings settings {};
    };
} // namespace mbp
