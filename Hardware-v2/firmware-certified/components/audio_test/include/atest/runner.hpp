// uses-cert: stamp-file GOLD 1CA0-6B64-8B9F-F27F
/// @file
/// The whole audio test.
#pragma once

#include <optional>

#include "atest/ports.hpp"
#include "atest/report.hpp"
#include "core/power_epoch.hpp"

namespace atest {

/// Tries the lines in the order of AudioLine and puts back what it changed.
/// It never switches the analog supply or the Bluetooth module on, and
/// writes nothing persistent. run() blocks for several seconds: it belongs
/// on a task that may wait, never the DSP or the radio task.
// uses-cert: stamp GOLD 837C-D5DC-1410-BCDD
class AudioTestRunner {
public:
    /// What the ports refer to must outlive the runner.
    // uses-cert: stamp GOLD 006E-C9F3-CCC2-8A67
    explicit AudioTestRunner(const AudioTestPorts& ports) noexcept
        : ports_(ports) {}

    /// Why the test may not start now; a query that touches nothing.
    [[nodiscard]] std::optional<Refusal> refusal() const;

    /// Checks again that it may start, then tries every line.
    [[nodiscard]] AudioTestReport run();

private:
    [[nodiscard]] std::optional<Refusal> chipRefusal() const;
    [[nodiscard]] std::optional<NotRunReason> stopReason(
        core::Instant<core::ms> started, core::PowerEpoch epoch) const;
    void tryLines(AudioTestReport& report) const;

    AudioTestPorts ports_;
};

}  // namespace atest
