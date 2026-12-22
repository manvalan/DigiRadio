// uses-cert: stamp-file GOLD 6507-3D1A-C511-073E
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
/// PENDING THE ARCHITECT'S DECISION: a failed peripheral is told as NotRun,
/// which holds the confirm back without rejecting (rolling back) the image:
/// a broken peripheral is not a broken firmware, and the board stays
/// reachable for /api/diag. To reject instead, return Failed on the
/// Outcome::Failed line; ISelfTestSource then expects the failure to be
/// kept across rechecks.
[[nodiscard]] boot::CheckResult confirmResultOf(Outcome outcome) noexcept;

/// The self-test of another source, with CheckId::Peripherals recorded from
/// the summary of the registry.
// uses-cert: stamp GOLD 2021-30C2-C94F-3459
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
