// uses-cert: stamp-file GOLD C46D-F5B8-2909-B5F2
/// @file
/// Waits between the reads of the release site. Values only.
#pragma once

#include <array>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace composition {

/// The wait after each read that did not reach the site, in order: 1, 5 and
/// 15 minutes. The last one is kept for every later read, because the
/// network may come late.
constexpr std::array<core::Delay<core::ms>, 3> kSiteReadRetryWaits{
    core::Delay<core::ms>{60000}, core::Delay<core::ms>{300000},
    core::Delay<core::ms>{900000}};

}  // namespace composition
