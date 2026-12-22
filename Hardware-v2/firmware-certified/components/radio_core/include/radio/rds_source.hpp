// uses-cert: stamp-file GOLD AAFF-C9E6-B55E-1912
/// @file
/// Port to the published RDS.
#pragma once

#include "radio/rds_snapshot.hpp"
#include "radio/rds_stats.hpp"

namespace radio {

/// The RDS as last published; reading it asks nothing of the radio.
// uses-cert: stamp GOLD 9E2E-B144-DBA4-7813
class IRdsSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IRdsSource() = default;

    /// A copy of the last picture; safe from any task.
    [[nodiscard]] virtual RdsSnapshot snapshot() const = 0;

    /// The reception counters published with it.
    [[nodiscard]] virtual RdsStats reception() const = 0;
};

}  // namespace radio
