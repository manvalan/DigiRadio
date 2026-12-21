// uses-cert: stamp-file GOLD 2B8A-8D68-5E27-929B
/// @file
/// A frequency the FM tuner can be set to.

#include "radio/fm_frequency.hpp"

namespace radio {

// uses-cert: stamp GOLD 4D63-7BED-57CC-339D
FmFrequency::FmFrequency(std::uint32_t khz) noexcept : khz_(khz)
{
}

// uses-cert: stamp GOLD 96FE-A9EE-312A-986E
RadioResult<FmFrequency> FmFrequency::fromKHz(std::uint32_t khz) noexcept
{
    const bool inBand = khz >= kFmBandBottomKhz && khz <= kFmBandTopKhz;
    if (!inBand || khz % kFmStepKhz != 0) {
        return std::unexpected(RadioError::BadArgument);
    }
    return FmFrequency(khz);
}

// uses-cert: stamp GOLD 4831-B1F1-EE1D-5000
std::uint32_t FmFrequency::kHz() const noexcept
{
    return khz_;
}

// uses-cert: stamp GOLD B486-569D-7932-56E9
std::uint16_t FmFrequency::chipUnits() const noexcept
{
    return static_cast<std::uint16_t>(khz_ / kFmChipUnitKhz);
}

}  // namespace radio
