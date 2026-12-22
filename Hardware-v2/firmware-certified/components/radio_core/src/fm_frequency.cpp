// uses-cert: stamp-file GOLD 3A15-EEBF-97A5-9765
/// @file
/// A frequency the FM tuner can be set to.

#include "radio/fm_frequency.hpp"

namespace radio {

// uses-cert: stamp GOLD 7FB7-5FF3-D16D-29B2
FmFrequency::FmFrequency(core::Frequency<core::kHz> frequency) noexcept
    : khz_(frequency)
{
}

// uses-cert: stamp GOLD 917C-6259-644B-A1D1
RadioResult<FmFrequency> FmFrequency::make(
    core::Frequency<core::kHz> frequency) noexcept
{
    const std::int32_t khz = frequency.value();
    const bool inBand = khz >= kFmBandBottomKhz && khz <= kFmBandTopKhz;
    if (!inBand || khz % kFmStepKhz != 0) {
        return std::unexpected(RadioError::BadArgument);
    }
    return FmFrequency(frequency);
}

// uses-cert: stamp GOLD 2299-D16E-1E1C-4EDD
core::Frequency<core::kHz> FmFrequency::frequency() const noexcept
{
    return khz_;
}

// uses-cert: stamp GOLD 6E3A-79E1-6DC2-335B
std::uint16_t FmFrequency::chipUnits() const noexcept
{
    return static_cast<std::uint16_t>(khz_.value() / kFmChipUnitKhz);
}

}  // namespace radio
