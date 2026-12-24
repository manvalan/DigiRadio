// uses-cert: stamp-file GOLD 82DC-73E2-29E8-F641
/// @file
/// Properties of the FM firmware.
#pragma once

#include <utility>

#include "radio/property_units.hpp"
#include "radio/fm_settings.hpp"
#include "radio/property.hpp"

namespace radio {

/// Makes the properties of the FM firmware.
// uses-cert: stamp GOLD EE38-D43C-DFA0-92B9
class FmProperties {
public:
    /// Lower limit of the seek, in the units of the chip.
    // uses-cert: stamp GOLD 73C6-71D5-EE16-2064
    [[nodiscard]] static constexpr Property seekBottom(
        const FmSeekBand& band) noexcept
    {
        return {PropertyId::FmSeekBottom, chipUnits(band.bottom())};
    }

    /// Upper limit of the seek, in the units of the chip.
    // uses-cert: stamp GOLD 3C64-763D-36E3-C317
    [[nodiscard]] static constexpr Property seekTop(
        const FmSeekBand& band) noexcept
    {
        return {PropertyId::FmSeekTop, chipUnits(band.top())};
    }

    /// Step of the seek, in the units of the chip.
    // uses-cert: stamp GOLD EA3B-6C14-7DB1-03B0
    [[nodiscard]] static constexpr Property seekSpacing(
        FmSeekSpacing spacing) noexcept
    {
        return {PropertyId::FmSeekSpacing, chipUnits(spacing.step())};
    }

    /// RDS decoder.
    // uses-cert: stamp GOLD F61F-40DF-2812-8DC2
    [[nodiscard]] static constexpr Property rdsConfig(
        RdsConfig config) noexcept
    {
        return {PropertyId::FmRdsConfig, PropertyValue{config.code()}};
    }

    /// Groups before the RDS interrupt.
    // uses-cert: stamp GOLD D113-AB57-210F-FC37
    [[nodiscard]] static constexpr Property rdsFifoDepth(
        RdsFifoDepth depth) noexcept
    {
        return {PropertyId::FmRdsFifoDepth, PropertyValue{depth.groups()}};
    }

    /// De-emphasis of the audio.
    // uses-cert: stamp GOLD B52F-65C4-CB31-5D7E
    [[nodiscard]] static constexpr Property deEmphasis(
        FmDeEmphasis emphasis) noexcept
    {
        return {PropertyId::FmDeEmphasis,
                PropertyValue{std::to_underlying(emphasis)}};
    }

    /// Valid station RSSI.
    // uses-cert: stamp GOLD 9C01-8AD5-4CDB-4E5D
    [[nodiscard]] static constexpr Property validRssi(
        FmValidRssi rssi) noexcept
    {
        return {PropertyId::FmValidRssi,
                PropertyValue{rssi.threshold.count}};
    }

    /// Valid station SNR.
    // uses-cert: stamp GOLD 1037-CA73-31E1-2F11
    [[nodiscard]] static constexpr Property validSnr(FmValidSnr snr) noexcept
    {
        const auto level =
            static_cast<std::uint16_t>(snr.threshold.value());
        return {PropertyId::FmValidSnr, PropertyValue{level}};
    }

private:
    /// A frequency in the 10 kHz units of the chip.
    // uses-cert: stamp GOLD 6EDF-F762-C3D5-7D40
    [[nodiscard]] static constexpr PropertyValue chipUnits(
        KiloHertz frequency) noexcept
    {
        return PropertyValue{static_cast<std::uint16_t>(frequency.value() /
                                          kFmChipUnitKhz)};
    }
};

}  // namespace radio
