// uses-cert: stamp-file GOLD 55A7-7360-32EC-23D6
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
// uses-cert: stamp GOLD 73E2-798E-157E-F3A0
struct minute {
    /// What the unit measures.
    using Dimension = core::dim::Time;
    /// Size of one unit, relative to the second.
    using Scale = std::ratio<kSecondsPerMinute>;
    /// Integer that holds the count.
    using Rep = std::int64_t;
};

}  // namespace svc
