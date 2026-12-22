// uses-cert: stamp-file GOLD 86A0-A195-E2F6-B463
/// @file
/// Outcome of the boot self-test checks, kept by check.
#pragma once

#include <array>
#include <cstddef>

#include "boot/boot_constants.hpp"

namespace boot {

/// Checks the boot self-test can record; one per part of the build.
/// Peripherals is the summary of the peripheral registry (component
/// diag_core): a source that does not add it leaves it NotRun.
enum class CheckId {
    Nvs,
    Wifi,
    HttpLoopback,
    TaskHeartbeat,
    GuardWrite,
    SafeSlotPresent,
    Peripherals
};

/// Outcome of one check. NotRun is the first value and counts as failed.
enum class CheckResult { NotRun, Passed, Failed };

/// Outcome of every self-test check. Starts with every check NotRun.
// uses-cert: stamp GOLD 5C48-38D8-6306-A4A2
class SelfTestReport {
public:
    /// Stores the outcome of a check, replacing an earlier one.
    void record(CheckId check, CheckResult outcome) noexcept;

    /// Outcome last recorded for a check.
    [[nodiscard]] CheckResult result(CheckId check) const noexcept;

    /// Number of checks whose outcome is the given one.
    [[nodiscard]] std::size_t countWith(CheckResult outcome) const noexcept;

    /// True only when every check has passed.
    [[nodiscard]] bool allPassed() const noexcept;

private:
    [[nodiscard]] static std::size_t indexOf(CheckId check) noexcept;

    std::array<CheckResult, kCheckCount> results_{};
};

}  // namespace boot
