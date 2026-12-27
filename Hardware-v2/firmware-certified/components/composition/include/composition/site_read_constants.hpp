// uses-cert: stamp-file GOLD 85D0-D2F0-EA6C-DF31
/// @file
/// Waits between the reads of the release site. Values only.
#pragma once

#include <array>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace composition {

/// The wait after each read of a trial, whatever it found, in order: 1, 2,
/// 5, 10, 15, 15, 15, 30 and 60 minutes (Architetto, 26/12). The last one is
/// kept for every later read: a manifest may come late, or be withdrawn.
constexpr std::array<core::Delay<core::ms>, 9> kSiteReadRetryWaits{
    core::Delay<core::ms>{60000},   core::Delay<core::ms>{120000},
    core::Delay<core::ms>{300000},  core::Delay<core::ms>{600000},
    core::Delay<core::ms>{900000},  core::Delay<core::ms>{900000},
    core::Delay<core::ms>{900000},  core::Delay<core::ms>{1800000},
    core::Delay<core::ms>{3600000}};

}  // namespace composition
