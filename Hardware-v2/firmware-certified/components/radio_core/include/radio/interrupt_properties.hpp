// uses-cert: stamp-file GOLD E542-5976-750C-E049
/// @file
/// Properties that route the chip events to INTB.
#pragma once

#include <utility>

#include "radio/property.hpp"

namespace radio {

/// Makes the INT_CTL properties.
// uses-cert: stamp GOLD C7EA-3749-28C4-0988
class InterruptProperties {
public:
    /// Enables the interrupt of a source.
    // uses-cert: stamp GOLD D5DC-0033-370A-0611
    [[nodiscard]] static constexpr Property enable(
        InterruptSource source) noexcept
    {
        return {PropertyId::InterruptEnable,
                PropertyValue{std::to_underlying(source)}};
    }

    /// Repeats the interrupt of a source until it is acknowledged.
    // uses-cert: stamp GOLD 1B79-D90B-BADA-2470
    [[nodiscard]] static constexpr Property repeat(
        InterruptSource source) noexcept
    {
        return {PropertyId::InterruptRepeat,
                PropertyValue{std::to_underlying(source)}};
    }
};

}  // namespace radio
