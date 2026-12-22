// uses-cert: stamp-file GOLD 0076-7C17-7843-A337
/// @file
/// An analog side the test switches.
#pragma once

#include <cstdint>

#include "radio/analog_state.hpp"

namespace radio_shell_test {

/// Answers what the test set; off and never powered at the start.
// uses-cert: stamp GOLD 5969-5EF7-FC82-E3DE
struct SetAnalog final : public radio::IAnalogState {
    /// What the test set.
    // uses-cert: stamp GOLD 3270-D770-F9E9-A97A
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD B1F7-E9D9-567F-ECC5
    [[nodiscard]] core::PowerEpoch powerCycles() const override
    {
        return cycles;
    }

    /// The state of the section.
    bool on = false;

    /// Power-ons so far.
    core::PowerEpoch cycles = core::PowerEpoch::first();
};

}  // namespace radio_shell_test
