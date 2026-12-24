// uses-cert: stamp-file GOLD AB5C-C19E-6FFC-8837
/// @file
/// A frequency the FM tuner can be set to.

#include "radio/fm_frequency.hpp"

namespace radio {

// uses-cert: stamp GOLD EED0-E77F-19FC-AE0F
FmFrequency::FmFrequency(core::Frequency<core::kHz> frequency) noexcept
    : khz_(frequency)
{
}

// uses-cert: stamp GOLD E73C-AEDD-41EC-ADDD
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

// uses-cert: stamp GOLD 9876-AE8D-AEEA-F901
core::Frequency<core::kHz> FmFrequency::frequency() const noexcept
{
    return khz_;
}

// uses-cert: stamp GOLD 67A4-CE9C-9DFC-05B8
std::uint16_t FmFrequency::chipUnits() const noexcept
{
    return static_cast<std::uint16_t>(khz_.value() / kFmChipUnitKhz);
}

}  // namespace radio
