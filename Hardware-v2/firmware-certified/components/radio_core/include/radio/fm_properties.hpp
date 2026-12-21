// uses-cert: stamp-file GOLD 3BE7-BE2D-7045-3A1E
/// @file
/// Properties of the FM firmware.
#pragma once

#include <utility>

#include "radio/fm_settings.hpp"
#include "radio/property.hpp"

namespace radio {

/// Makes the properties of the FM firmware.
// uses-cert: stamp GOLD F43B-F7BF-BC27-263C
class FmProperties {
public:
    /// Lower limit of the seek, in the units of the chip.
    // uses-cert: stamp GOLD 9520-F79C-DDCE-C7DD
    [[nodiscard]] static constexpr Property seekBottom(
        const FmSeekBand& band) noexcept
    {
        return {PropertyId::FmSeekBottom, chipUnits(band.bottom())};
    }

    /// Upper limit of the seek, in the units of the chip.
    // uses-cert: stamp GOLD 4169-3BDE-EC53-B76D
    [[nodiscard]] static constexpr Property seekTop(
        const FmSeekBand& band) noexcept
    {
        return {PropertyId::FmSeekTop, chipUnits(band.top())};
    }

    /// Step of the seek, in the units of the chip.
    // uses-cert: stamp GOLD 102A-BB70-E192-FD5D
    [[nodiscard]] static constexpr Property seekSpacing(
        FmSeekSpacing spacing) noexcept
    {
        return {PropertyId::FmSeekSpacing, chipUnits(spacing.step())};
    }

    /// RDS decoder.
    // uses-cert: stamp GOLD 0EAA-D8E5-59F5-7258
    [[nodiscard]] static constexpr Property rdsConfig(
        RdsConfig config) noexcept
    {
        return {PropertyId::FmRdsConfig, PropertyValue{config.code()}};
    }

    /// Groups before the RDS interrupt.
    // uses-cert: stamp GOLD 67AA-7C47-FAD8-4B7A
    [[nodiscard]] static constexpr Property rdsFifoDepth(
        RdsFifoDepth depth) noexcept
    {
        return {PropertyId::FmRdsFifoDepth, PropertyValue{depth.groups()}};
    }

    /// De-emphasis of the audio.
    // uses-cert: stamp GOLD 0A41-06E2-907C-7D0E
    [[nodiscard]] static constexpr Property deEmphasis(
        FmDeEmphasis emphasis) noexcept
    {
        return {PropertyId::FmDeEmphasis,
                PropertyValue{std::to_underlying(emphasis)}};
    }

    /// Valid station RSSI.
    // uses-cert: stamp GOLD A1E5-E7B3-47FB-3BD8
    [[nodiscard]] static constexpr Property validRssi(
        FmValidRssi rssi) noexcept
    {
        return {PropertyId::FmValidRssi,
                PropertyValue{rssi.threshold.count}};
    }

    /// Valid station SNR.
    // uses-cert: stamp GOLD 8F75-378D-53A0-A70E
    [[nodiscard]] static constexpr Property validSnr(FmValidSnr snr) noexcept
    {
        return {PropertyId::FmValidSnr, PropertyValue{snr.threshold.count}};
    }

private:
    /// A frequency in the 10 kHz units of the chip.
    // uses-cert: stamp GOLD 429E-A832-57BB-ADC4
    [[nodiscard]] static constexpr PropertyValue chipUnits(
        KiloHertz frequency) noexcept
    {
        return PropertyValue{static_cast<std::uint16_t>(frequency.count /
                                                        kFmChipUnitKhz)};
    }
};

}  // namespace radio
