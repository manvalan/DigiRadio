// uses-cert: stamp-file GOLD 7398-D43F-892F-3E6B
/// @file
/// Properties of the DAB firmware.
#pragma once

#include <utility>

#include "radio/property.hpp"

namespace radio {

/// Makes the properties of the DAB firmware.
// uses-cert: stamp GOLD F513-A6AE-C3E1-DD53
class DabProperties {
public:
    /// ACF functions.
    // uses-cert: stamp GOLD C14B-4EFD-B6F8-D7ED
    [[nodiscard]] static constexpr Property acf(DabAcf functions) noexcept
    {
        return {PropertyId::DabAcfEnable,
                PropertyValue{std::to_underlying(functions)}};
    }

    /// XPAD types.
    // uses-cert: stamp GOLD A691-ECDA-F76C-F120
    [[nodiscard]] static constexpr Property xpad(DabXpadSet types) noexcept
    {
        return {PropertyId::DabXpadEnable,
                PropertyValue{std::to_underlying(types)}};
    }

    /// Data service interrupt.
    // uses-cert: stamp GOLD 3EA3-BF2A-7B3A-8B3C
    [[nodiscard]] static constexpr Property serviceIntSource(
        DabServiceIntSource source) noexcept
    {
        return {PropertyId::DabServiceIntSource,
                PropertyValue{std::to_underlying(source)}};
    }

    /// DAB event interrupt.
    // uses-cert: stamp GOLD 3BF2-A375-15AB-0A0C
    [[nodiscard]] static constexpr Property eventIntSource(
        DabEventSource source) noexcept
    {
        return {PropertyId::DabEventIntSource,
                PropertyValue{std::to_underlying(source)}};
    }

    /// One of the unnamed properties with its legacy value.
    // uses-cert: stamp GOLD 40F4-BA15-0D88-1C39
    [[nodiscard]] static constexpr Property legacySetting(
        DabLegacySetting setting) noexcept
    {
        const auto at = std::to_underlying(setting);
        return {kDabLegacyIds[at], PropertyValue{kDabLegacyValues[at]}};
    }
};

}  // namespace radio
