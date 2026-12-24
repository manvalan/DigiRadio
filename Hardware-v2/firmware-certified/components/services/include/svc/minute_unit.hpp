// uses-cert: stamp-file GOLD ABFC-0245-94BF-29A0
/// @file
/// The minute. core has no such unit yet: this one is local to the
/// services until core offers it.
#pragma once

#include <cstdint>
#include <ratio>

#include "core/units.hpp"
#include "svc/clock_constants.hpp"

namespace svc {

/// Minutes.
// uses-cert: stamp GOLD 250D-C134-A720-EF63
struct minute {
    /// What the unit measures.
    using Dimension = core::dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::ratio<kSecondsPerMinute>;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

}  // namespace svc
