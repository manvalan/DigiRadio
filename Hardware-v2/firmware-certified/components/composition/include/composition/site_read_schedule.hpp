// uses-cert: stamp-file GOLD 7346-F133-C6D6-62F5
/// @file
/// When the release site is read.
#pragma once

#include <cstddef>
#include <optional>

#include "core/point.hpp"
#include "core/units.hpp"

namespace composition {

/// What a turn of the periodic work does about the read.
enum class SiteReadTurn { Submit, Wait };

/// The reads of a trial: the first at once, the others after growing waits,
/// whatever the site answered, since the manifest may change during the
/// trial. Pure: the instant is given.
// uses-cert: stamp GOLD 0FDC-CA35-ECCE-11DA
class SiteReadSchedule {
public:
    /// Submit when a read is due at this instant.
    [[nodiscard]] SiteReadTurn turnAt(
        core::Instant<core::ms> now) const noexcept;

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
