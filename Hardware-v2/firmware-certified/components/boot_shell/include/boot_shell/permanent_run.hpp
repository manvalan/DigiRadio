// uses-cert: stamp-file GOLD 834F-6BD0-AC06-8B74
/// @file
/// Stop condition of the board's periodic loops: they run for as long as the
/// board is on.
#pragma once

#include "boot/run_condition.hpp"

namespace boot_shell {

/// Keeps a periodic loop running forever. It is the only stop condition the
/// board wires into the confirm task; the loop itself has no exit of its own.
// uses-cert: stamp GOLD 5190-0DD1-5C80-5C15
class PermanentRun final : public boot::IRunCondition {
public:
    /// True: the board never asks a loop to stop.
    [[nodiscard]] bool keepRunning() const override;
};

}  // namespace boot_shell
