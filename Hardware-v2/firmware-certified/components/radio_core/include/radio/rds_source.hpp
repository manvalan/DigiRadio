// uses-cert: stamp-file GOLD 72EF-D809-4ED5-295B
/// @file
/// Port to the published RDS.
#pragma once

#include "radio/rds_snapshot.hpp"

namespace radio {

/// The RDS as last published; reading it asks nothing of the radio.
// uses-cert: stamp GOLD 9A9F-4DFE-FCDA-497F
class IRdsSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IRdsSource() = default;

    /// A copy of the last picture; safe from any task.
    [[nodiscard]] virtual RdsSnapshot snapshot() const = 0;
};

}  // namespace radio
