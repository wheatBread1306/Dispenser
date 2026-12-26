#pragma once

#include <juce_dsp/juce_dsp.h>
#include "CascadeAPF.h"

class Manager final
{
public:
    Manager() = default;

    void prepare(const juce::dsp::ProcessSpec& spec) noexcept;
    void process(const juce::dsp::AudioBlock<float>& block) noexcept;
    void setParams(float frequency, float resonance, float drift) noexcept;
    void reset() noexcept;

    // Only stores the requested level; process() crossfades to it
    void setLevel(const size_t newLevel) noexcept
    {
        level = std::clamp(newLevel, 1uz, 8uz);
    }

    auto getLevel() const noexcept
    {
        return level;
    }

    [[nodiscard]] size_t getLatency() const noexcept { return level * 7; }

private:
    static constexpr double FADE_SECONDS = 0.02;
    static constexpr size_t FADE_CHUNK_SIZE = 256;

    void startFade() noexcept;
    void processStages(const juce::dsp::AudioBlock<float>& block, size_t begin, size_t end) noexcept;
    void processFade(const juce::dsp::AudioBlock<float>& block) noexcept;

    std::array<CascadeAPF, 8> apfs{};
    size_t level{1};

    size_t activeLevel{1};
    size_t previousLevel{1};
    size_t fadeLength{1};
    size_t fadeRemaining{0};
    bool skipNextFade{true};

    std::array<std::array<float, FADE_CHUNK_SIZE>, 2> fadeBuffer{};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Manager)
};
