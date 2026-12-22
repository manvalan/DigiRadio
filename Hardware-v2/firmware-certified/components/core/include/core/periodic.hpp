// uses-cert: stamp-file GOLD AF08-9D51-6CB6-91C3
/// @file
/// Port of the work that a task does once per period.
#pragma once

#include "core/point.hpp"

namespace core {

/// A piece of work driven by a periodic task: the task calls it once per
/// period with the instant, and the work decides alone whether anything is
/// due.
// uses-cert: stamp GOLD 688C-67E5-E64F-BCDB
class IPeriodic {
public:
    /// Lets the concrete work release its resources.
    virtual ~IPeriodic() = default;

    /// Does what is due at the given instant.
    virtual void tick(Instant<ms> now) = 0;
};

}  // namespace core
