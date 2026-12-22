// uses-cert: stamp-file GOLD 5C01-6DDD-C3CE-CB69
/// @file
/// Properties of the DAB firmware.
#pragma once

#include <utility>

#include "radio/property.hpp"

namespace radio {

/// Makes the properties of the DAB firmware.
// uses-cert: stamp GOLD E083-FE2D-292A-4523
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

    /// One reception or event property with its configured value.
    // uses-cert: stamp GOLD A035-8BD6-25B3-0BE2
    [[nodiscard]] static constexpr Property setting(
        DabSetting which) noexcept
    {
        const auto at = std::to_underlying(which);
        return {kDabSettingIds[at], PropertyValue{kDabSettingValues[at]}};
    }
};

}  // namespace radio
