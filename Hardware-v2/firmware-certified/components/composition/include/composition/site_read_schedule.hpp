// uses-cert: stamp-file GOLD 4A7B-7BEB-99DC-5EF6
/// @file
/// When the release site is read.
#pragma once

#include <cstddef>
#include <optional>

#include "api/site_approval_status.hpp"
#include "core/point.hpp"
#include "core/units.hpp"

namespace composition {

/// What a turn of the periodic work does about the read.
enum class SiteReadTurn { Submit, Wait };

/// One definitive read per boot: the first at once, the others after growing
/// waits while the site is not reached. Pure: the instant is given.
// uses-cert: stamp GOLD 14D0-0807-5280-8F4F
class SiteReadSchedule {
public:
    /// Submit when a read is due at this instant, after that outcome.
    [[nodiscard]] SiteReadTurn turnAt(
        core::Instant<core::ms> now,
        api::SiteApprovalOutcome found) const noexcept;

    /// Records that the worker took the read at this instant. A refused one
    /// is not recorded, so the next turn asks again.
    void submitted(core::Instant<core::ms> now) noexcept;

private:
    /// Instant of the last read taken; empty before the first one.
    std::optional<core::Instant<core::ms>> last_{};
    /// Waits already spent, up to the last one of the list.
    std::size_t waits_ = 0;
};

}  // namespace composition
