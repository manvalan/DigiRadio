// uses-cert: stamp-file GOLD 5F61-996A-29CD-9BEA
/// @file
/// When the installer is given a visit.
#pragma once

#include <optional>

#include "core/periodic.hpp"
#include "core/point.hpp"
#include "net_shell/background_job.hpp"
#include "recovery/installer_ports.hpp"

namespace recovery_shell {

/// What the work looks at and submits to; all of it outlives the work.
// uses-cert: stamp GOLD C3BA-C761-4B86-B500
struct RecoveryPeriodicParts {
    /// The board.
    const recovery::IInstallFacts& facts;
    /// The slot of the long worker.
    net_shell::IJobSlot& slot;
    /// The visit.
    net_shell::IBackgroundJob& job;
};

/// Submits the job when the board may install, at most once every
/// kRecoveryInterval. While a condition of the board fails, as with the
/// analog section on, nothing is submitted and the next tick asks again.
// uses-cert: stamp GOLD 3067-A7AC-954A-5210
class RecoveryPeriodic final : public core::IPeriodic {
public:
    /// Binds the work to its collaborators.
    // uses-cert: stamp GOLD 13AA-D775-1CC2-908A
    explicit RecoveryPeriodic(const RecoveryPeriodicParts& parts) noexcept
        : parts_(parts)
    {
    }

    /// Submits the job when it is due.
    void tick(core::Instant<core::ms> now) override;

private:
    RecoveryPeriodicParts parts_;
    /// Instant of the last visit taken; empty before the first one.
    std::optional<core::Instant<core::ms>> last_{};
};

}  // namespace recovery_shell
