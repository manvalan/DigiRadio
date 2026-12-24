// uses-cert: stamp-file GOLD 4F50-868C-A712-9804
/// @file
/// Counters of the RDS reception.
#pragma once

#include <cstdint>

namespace radio {

/// Since the tuner was made.
// uses-cert: stamp GOLD CF3C-5C15-3BC3-F7D8
struct RdsStats {
    /// Groups read.
    std::uint32_t read = 0;
    /// Groups dropped because block B was lost.
    std::uint32_t rejected = 0;
    /// Times the chip said it had dropped groups.
    std::uint32_t losses = 0;
};

}  // namespace radio
