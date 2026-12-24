// uses-cert: stamp-file GOLD 8266-7205-334B-F5E9
/// @file
/// An analog side the test switches.
#pragma once

#include <cstdint>

#include "radio/analog_state.hpp"

namespace radio_shell_test {

/// Answers what the test set; off and never powered at the start.
// uses-cert: stamp GOLD E131-731B-9CC0-6F97
struct SetAnalog final : public radio::IAnalogState {
    /// What the test set.
    // uses-cert: stamp GOLD C3FF-7EC3-1B26-14AA
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD D3B8-DD9B-4E04-4342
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
