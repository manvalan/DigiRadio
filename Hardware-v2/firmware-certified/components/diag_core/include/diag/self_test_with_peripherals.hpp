// uses-cert: stamp-file GOLD D66C-48F6-A03C-6BC8
/// @file
/// Adds the peripheral checks to the boot self-test, so that the confirm
/// policy waits for them without being changed.
#pragma once

#include "boot/self_test_report.hpp"
#include "boot/self_test_source.hpp"
#include "diag/diag_check.hpp"
#include "diag/diag_registry.hpp"

namespace diag {

/// What the confirm policy is told about the peripherals.
///
/// Only Required checks reach the outcome told here.
///
/// A refused registration, or an expected Required check nobody registered,
/// is a defect of the firmware, so it is Failed and the image is rejected. A
/// failed peripheral is told as NotRun, which holds the confirm back without
/// rejecting (rolling back) the image: a broken peripheral is not a broken
/// firmware, and the board stays reachable for /api/diag. A NotRun from here
/// drops the hour the confirm cycle counts, so the hour starts again once the
/// peripheral passes.
[[nodiscard]] boot::CheckResult confirmResultOf(
    Outcome outcome, Registrations registrations,
    Coverage coverage) noexcept;

/// The self-test of another source, with CheckId::Peripherals recorded from
/// the summary of the registry.
// uses-cert: stamp GOLD B424-3F62-E83D-479E
class SelfTestWithPeripherals final : public boot::ISelfTestSource {
public:
    /// Both references must outlive this object.
    SelfTestWithPeripherals(boot::ISelfTestSource& inner,
                            const DiagRegistry& registry) noexcept;

    /// Report of the inner source plus the peripherals, as they are now.
    [[nodiscard]] boot::SelfTestReport report() const override;

    /// Runs the inner checks again. The peripheral checks cache their own
    /// readings, so there is nothing else to run.
    void recheck() override;

private:
    boot::ISelfTestSource& inner_;
    const DiagRegistry& registry_;
};

}  // namespace diag
