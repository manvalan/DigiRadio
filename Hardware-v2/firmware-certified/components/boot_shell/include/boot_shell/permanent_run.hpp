// uses-cert: stamp-file GOLD FB0F-E8D2-D219-0E64
/// @file
/// Stop condition of the board's periodic loops: they run for as long as the
/// board is on.
#pragma once

#include "boot/run_condition.hpp"

namespace boot_shell {

/// Keeps a periodic loop running forever. It is the only stop condition the
/// board wires into the confirm task; the loop itself has no exit of its own.
// uses-cert: stamp GOLD DBF4-B8DA-DB85-6DF6
class PermanentRun final : public boot::IRunCondition {
public:
    /// True: the board never asks a loop to stop.
    [[nodiscard]] bool keepRunning() const override;
};

}  // namespace boot_shell
