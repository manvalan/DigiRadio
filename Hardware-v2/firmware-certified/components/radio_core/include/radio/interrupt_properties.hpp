// uses-cert: stamp-file GOLD 8A7C-9758-120D-8381
/// @file
/// Properties that route the chip events to INTB.
#pragma once

#include <utility>

#include "radio/property.hpp"

namespace radio {

/// Makes the INT_CTL properties.
// uses-cert: stamp GOLD 4EF2-054A-D7B2-FF0C
class InterruptProperties {
public:
    /// Enables the interrupt of a source.
    // uses-cert: stamp GOLD 3A84-7199-1FCD-A572
    [[nodiscard]] static constexpr Property enable(
        InterruptSource source) noexcept
    {
        return {PropertyId::InterruptEnable,
                PropertyValue{std::to_underlying(source)}};
    }

    /// Repeats the interrupt of a source until it is acknowledged.
    // uses-cert: stamp GOLD 1D52-13A8-C3BD-A8F6
    [[nodiscard]] static constexpr Property repeat(
        InterruptSource source) noexcept
    {
        return {PropertyId::InterruptRepeat,
                PropertyValue{std::to_underlying(source)}};
    }
};

}  // namespace radio
