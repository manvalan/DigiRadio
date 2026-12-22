// uses-cert: stamp-file GOLD D53C-FC48-5886-58A8
/// @file
/// An analog side the test switches.
#pragma once

#include <cstdint>

#include "radio/analog_state.hpp"

namespace radio_shell_test {

/// Answers what the test set; off and never powered at the start.
// uses-cert: stamp GOLD 2C99-E1EC-A7E0-3904
struct SetAnalog final : public radio::IAnalogState {
    /// What the test set.
    // uses-cert: stamp GOLD 3270-D770-F9E9-A97A
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD C044-1665-A91D-BEF6
    [[nodiscard]] std::uint32_t powerCycles() const override
    {
        return cycles;
    }

    /// The state of the section.
    bool on = false;

    /// Power-ons so far.
    std::uint32_t cycles = 0;
};

}  // namespace radio_shell_test
