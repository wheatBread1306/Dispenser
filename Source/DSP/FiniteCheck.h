#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>

// Bit test: fast-math folds std::isnan and std::isinf away
struct FiniteCheck final
{
    FiniteCheck() = delete;

    [[nodiscard]] static bool hasNonFinite(const float* const __restrict samples, const int numSamples) noexcept
    {
        std::uint32_t maxBits = 0;
        for (int i = 0; i < numSamples; ++i)
            maxBits = std::max(maxBits, std::bit_cast<std::uint32_t>(samples[i]) & 0x7FFFFFFFu);
        return maxBits >= 0x7F800000u;
    }
};
