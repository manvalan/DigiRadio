// uses-cert: stamp-file GOLD 415E-33B8-F073-9B69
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

/// Whether something seen by the self-test keeps the image unconfirmed for
/// the rest of the boot, without rejecting it.
enum class ConfirmHold { None, ForBoot };

/// Outcome of every self-test check. Starts with every check NotRun.
// uses-cert: stamp GOLD C93C-868B-2204-0E95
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

    /// Keeps the image unconfirmed for the rest of the boot, whatever the
    /// checks read later. It is never undone.
    void holdConfirm() noexcept;

    /// ForBoot once holdConfirm() was called.
    [[nodiscard]] ConfirmHold confirmHold() const noexcept;

private:
    [[nodiscard]] static std::size_t indexOf(CheckId check) noexcept;

    std::array<CheckResult, kCheckCount> results_{};
    ConfirmHold hold_ = ConfirmHold::None;
};

}  // namespace boot
