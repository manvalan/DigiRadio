// uses-cert: stamp-file GOLD B4D3-DC51-E39C-28CC
/// @file
/// Port to the published RDS.
#pragma once

#include "radio/rds_snapshot.hpp"
#include "radio/rds_stats.hpp"

namespace radio {

/// The RDS as last published; reading it asks nothing of the radio.
// uses-cert: stamp GOLD D993-60D4-40A7-B6E6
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
