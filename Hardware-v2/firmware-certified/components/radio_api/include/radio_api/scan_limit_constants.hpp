// uses-cert: stamp-file GOLD DDBF-8D32-59DB-10DE
/// @file
/// How long each scan route may wait, and the time its job may take.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace radio_api {


/// Limit of a route and budget of the job, which ends first and answers
/// what it has.
// uses-cert: stamp GOLD B60E-447D-BFAD-F3D9
struct ScanLimits {
    /// The caller waits at most this long.
    core::Delay<core::ms> route;
    /// The job may take this long.
    core::Delay<core::ms> budget;
};

/// Longest route of a find in FM: the app gives up at 15 s.
constexpr core::Delay<core::ms> kFindFmRoute{14000};

/// Time of the route of a find in FM left to restore the listening.
constexpr core::Delay<core::ms> kFindFmMargin{1000};

/// Time of the route of a find in DAB left to restore the listening.
constexpr core::Delay<core::ms> kFindDabMargin{5000};

/// Time of the route of a band scan left to restore the listening.
constexpr core::Delay<core::ms> kFullScanMargin{10000};

/// POST /api/tuner/spectrum: the reply to the start, and the sweep.
constexpr ScanLimits kSpectrumLimits{core::Delay<core::ms>{1000},
                                     core::Delay<core::ms>{120000}};

/// POST /api/tuner/antenna-curve: the reply to the start, and the curve. Six
/// channels of 32 points, each a DAB tune and three readings, take about
/// a minute; the rest is room for a slow chip.
constexpr ScanLimits kCurveLimits{core::Delay<core::ms>{1000},
                                  core::Delay<core::ms>{180000}};

/// Entries copied from the scan data at a time.
constexpr std::size_t kScanCopyChunk = 8;

}  // namespace radio_api
