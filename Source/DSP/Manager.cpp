#include "Manager.h"

void Manager::prepare(const juce::dsp::ProcessSpec& spec) noexcept
{
    for (auto& apf : apfs)
    {
        apf.prepare(spec);
    }

    fadeLength = std::max(static_cast<size_t>(spec.sampleRate * FADE_SECONDS), 1uz);
    fadeRemaining = 0;
    skipNextFade = true;
}

void Manager::process(const juce::dsp::AudioBlock<float>& block) noexcept
{
    if (skipNextFade)
    {
        activeLevel = level;
        skipNextFade = false;
    }

    const auto numSamples = block.getNumSamples();

    for (size_t pos = 0; pos < numSamples;)
    {
        if (fadeRemaining == 0 && activeLevel != level)
            startFade();

        if (fadeRemaining == 0)
        {
            processStages(block.getSubBlock(pos), 0, activeLevel);
            return;
        }

        const auto chunkSize = std::min({numSamples - pos, fadeRemaining, FADE_CHUNK_SIZE});
        processFade(block.getSubBlock(pos, chunkSize));
        pos += chunkSize;
    }
}

void Manager::startFade() noexcept
{
    // Newly enabled stages still hold the state from the last time they were used
    for (size_t i = activeLevel; i < level; ++i)
    {
        apfs[i].reset();
    }

    // They output silence until the signal has passed through, so hold the fade until then
    const auto warmUp = level > activeLevel ? (level - activeLevel) * CascadeAPF::getLatency() : 0uz;

    previousLevel = activeLevel;
    activeLevel = level;
    fadeRemaining = fadeLength + warmUp;
}

void Manager::processStages(const juce::dsp::AudioBlock<float>& block, const size_t begin, const size_t end) noexcept
{
    for (size_t i = begin; i < end; ++i)
    {
        apfs[i].process(block);
    }
}

void Manager::processFade(const juce::dsp::AudioBlock<float>& block) noexcept
{
    const auto numChannels = std::min(block.getNumChannels(), fadeBuffer.size());
    const auto numSamples = block.getNumSamples();
    const auto [lower, upper] = std::minmax({previousLevel, activeLevel});

    // The stages are in series, so the lower level's output is a tap on the way to the upper one
    processStages(block, 0, lower);
    for (size_t ch = 0; ch < numChannels; ++ch)
    {
        std::copy_n(block.getChannelPointer(ch), numSamples, fadeBuffer[ch].data());
    }
    processStages(block, lower, upper);

    const bool fadingUp = activeLevel > previousLevel;
    const float step = 1.0f / static_cast<float>(fadeLength);
    const auto fadePosition = static_cast<int>(fadeLength) - static_cast<int>(fadeRemaining); // Negative during warm-up

    for (size_t ch = 0; ch < numChannels; ++ch)
    {
        auto* __restrict upperOut = block.getChannelPointer(ch);
        const auto* __restrict lowerOut = fadeBuffer[ch].data();

        for (size_t s = 0; s < numSamples; ++s)
        {
            const float progress = static_cast<float>(std::max(fadePosition + static_cast<int>(s) + 1, 0)) * step;
            const float curve = progress * progress * (3.0f - 2.0f * progress); // S-curve
            const float upperGain = fadingUp ? curve : 1.0f - curve;
            upperOut[s] = lowerOut[s] + (upperOut[s] - lowerOut[s]) * upperGain;
        }
    }

    fadeRemaining -= numSamples;
}

void Manager::setParams(const float frequency, const float resonance, const float drift) noexcept
{
    for (auto& apf : apfs)
    {
        apf.setParams(frequency,resonance,drift);
    }
}

void Manager::reset() noexcept
{
    for (auto& apf : apfs)
    {
        apf.reset();
    }

    fadeRemaining = 0;
    skipNextFade = true;
}
