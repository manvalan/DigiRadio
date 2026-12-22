// uses-cert: stamp-file GOLD 4AE4-327E-3CE7-C0EB
/// @file
/// How long each scan route may wait, and the time its job may take.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace radio_api {

/// Limit of a route and budget of the job, which ends first and answers
/// what it has.
// uses-cert: stamp GOLD 8834-3DCC-42F4-F486
struct ScanLimits {
    /// The caller waits at most this long.
    core::Delay<core::ms> route;
    /// The job may take this long.
    core::Delay<core::ms> budget;
};

/// POST /api/tuner/scan.
constexpr ScanLimits kFindFmLimits{core::Delay<core::ms>{14000},
                                   core::Delay<core::ms>{13000}};
constexpr ScanLimits kFindDabLimits{core::Delay<core::ms>{85000},
                                    core::Delay<core::ms>{80000}};

/// POST /api/tuner/scan/full.
constexpr ScanLimits kFullFmLimits{core::Delay<core::ms>{110000},
                                   core::Delay<core::ms>{100000}};
constexpr ScanLimits kFullDabLimits{core::Delay<core::ms>{115000},
                                    core::Delay<core::ms>{110000}};

/// POST /api/tuner/spectrum: the reply to the start, and the sweep.
constexpr ScanLimits kSpectrumLimits{core::Delay<core::ms>{1000},
                                     core::Delay<core::ms>{120000}};

/// Entries copied from the scan data at a time.
constexpr std::size_t kScanCopyChunk = 8;

}  // namespace radio_api
