// uses-cert: stamp-file GOLD 35AC-C7C5-D99E-9602
/// @file
/// A periodic work that waits to be woken.
#pragma once

#include <atomic>

#include "core/periodic.hpp"

namespace setup_ap {

/// Stands in the list of a task and passes no tick until it is woken. The
/// composition wakes the access point only when the boot is not in minimal
/// mode, so there is none in it.
// uses-cert: stamp GOLD DDC1-347A-823A-5FBD
class DormantPeriodic final : public core::IPeriodic {
public:
    /// Uses the work, which the caller keeps alive; starts dormant.
    explicit DormantPeriodic(core::IPeriodic& work) noexcept;

    /// From now on every tick reaches the work. Safe from any task.
    void wake() noexcept;

    /// Ticks the work, once woken.
    void tick(core::Instant<core::ms> now) override;

private:
    core::IPeriodic& work_;
    std::atomic<bool> awake_{false};
};

}  // namespace setup_ap
