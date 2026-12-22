// uses-cert: stamp-file GOLD 8E43-9CDF-54D1-807B
/// @file
/// Counters of the RDS reception.
#pragma once

#include <cstdint>

namespace radio {

/// Since the tuner was made.
// uses-cert: stamp GOLD 84DB-9712-018D-7702
struct RdsStats {
    /// Groups read.
    std::uint32_t read = 0;
    /// Groups dropped because block B was lost.
    std::uint32_t rejected = 0;
    /// Times the chip said it had dropped groups.
    std::uint32_t losses = 0;
};

}  // namespace radio
