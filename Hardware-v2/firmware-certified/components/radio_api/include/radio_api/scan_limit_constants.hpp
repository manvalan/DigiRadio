// uses-cert: stamp-file GOLD 3431-01A6-CD23-129B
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

/// POST /api/tuner/xtal-job: the reply to the start, and the job. Sixteen
/// CTUN trials of about 7.5 s each (a boot, a tune, 1 s of settling and
/// 20 readings 300 ms apart) and two stations take about 140 s; the rest is
/// room for a slow chip. The factory waits as long as a start.
constexpr ScanLimits kCrystalJobLimits{core::Delay<core::ms>{1000},
                                       core::Delay<core::ms>{240000}};

/// Entries copied from the scan data at a time.
constexpr std::size_t kScanCopyChunk = 8;

}  // namespace radio_api
