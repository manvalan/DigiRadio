// uses-cert: stamp-file GOLD 3A83-DC87-0F62-1A1B
/// @file
/// Wall clock time in UTC. core has no such type yet: this one is local to
/// the services until core offers it.
#pragma once

#include "core/point.hpp"
#include "core/units.hpp"

namespace svc {

/// Origin of the wall clock: 1970-01-01 00:00:00 UTC.
// uses-cert: stamp GOLD 7DDE-173F-21AF-353A
struct UnixOrigin {};

/// An instant of UTC, in seconds from the origin; negative before it.
using UtcTime = core::Point<core::s, UnixOrigin>;

}  // namespace svc
