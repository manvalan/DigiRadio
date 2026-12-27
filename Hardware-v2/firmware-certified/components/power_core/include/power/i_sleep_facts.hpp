// uses-cert: stamp-file GOLD DE90-9DEE-AD01-6EBE
/// @file
/// Where the decision of the sleep reads its facts.
#pragma once

#include "core/point.hpp"
#include "power/sleep_types.hpp"

namespace power {

/// Reads, at once, what the decision of the sleep looks at. Changes
/// nothing.
// uses-cert: stamp GOLD 2934-A6E3-E5F6-56EA
class ISleepFacts {
public:
    /// Implementations are released through this interface.
    virtual ~ISleepFacts() = default;

    /// The facts at that instant.
    [[nodiscard]] virtual SleepFacts read(
        core::Instant<core::ms> now) const = 0;
};

}  // namespace power
