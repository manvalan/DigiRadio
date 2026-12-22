// uses-cert: stamp-file GOLD 24AE-3BD3-7C7F-52FA
/// @file
/// Clock time of group 4A, and whether it can be trusted.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "radio/fm_time.hpp"
#include "radio/rds_group.hpp"

namespace radio {

/// The UTC of a 4A group; empty for another group, rejected blocks or
/// values that make no time between 1970 and 2099. A station that has not
/// set its clock sends zeros.
[[nodiscard]] std::optional<UtcTime> decodeClockTime(
    const RdsGroup& group) noexcept;

/// Keeps the last time, and the last one that two reads agree on.
// uses-cert: stamp GOLD 6105-2139-86BA-B587
class CtTracker {
public:
    /// Takes a 4A group read at this instant; other groups are ignored.
    void apply(const RdsGroup& group, core::Instant<core::ms> at) noexcept;

    /// The last time heard.
    [[nodiscard]] std::optional<FmTimeReading> latest() const noexcept;

    /// The last time that moved as the board clock did since the one before.
    [[nodiscard]] std::optional<FmTimeReading> trusted() const noexcept;

    /// Forgets the station.
    void reset() noexcept;

private:
    std::optional<FmTimeReading> last_;
    std::optional<FmTimeReading> trusted_;
};

}  // namespace radio
