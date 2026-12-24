// uses-cert: stamp-file GOLD 29AE-3DDE-AE9A-FB20
/// @file
/// Properties of the DAB firmware.
#pragma once

#include <utility>

#include "radio/property.hpp"

namespace radio {

/// Makes the properties of the DAB firmware.
// uses-cert: stamp GOLD 88F0-A16F-93DC-ECE1
class DabProperties {
public:
    /// ACF functions.
    // uses-cert: stamp GOLD 1666-176F-566E-722A
    [[nodiscard]] static constexpr Property acf(DabAcf functions) noexcept
    {
        return {PropertyId::DabAcfEnable,
                PropertyValue{std::to_underlying(functions)}};
    }

    /// XPAD types.
    // uses-cert: stamp GOLD FAA3-8821-4D32-8246
    [[nodiscard]] static constexpr Property xpad(DabXpadSet types) noexcept
    {
        return {PropertyId::DabXpadEnable,
                PropertyValue{std::to_underlying(types)}};
    }

    /// Data service interrupt.
    // uses-cert: stamp GOLD 8100-1410-73F7-7AC5
    [[nodiscard]] static constexpr Property serviceIntSource(
        DabServiceIntSource source) noexcept
    {
        return {PropertyId::DabServiceIntSource,
                PropertyValue{std::to_underlying(source)}};
    }

    /// DAB event interrupt.
    // uses-cert: stamp GOLD 3B5B-ED8A-AE6C-D2CE
    [[nodiscard]] static constexpr Property eventIntSource(
        DabEventSource source) noexcept
    {
        return {PropertyId::DabEventIntSource,
                PropertyValue{std::to_underlying(source)}};
    }

    /// One reception or event property with its configured value.
    // uses-cert: stamp GOLD 70D3-AF29-634A-4C85
    [[nodiscard]] static constexpr Property setting(
        DabSetting which) noexcept
    {
        const auto at = std::to_underlying(which);
        return {kDabSettingIds[at], PropertyValue{kDabSettingValues[at]}};
    }
};

}  // namespace radio
