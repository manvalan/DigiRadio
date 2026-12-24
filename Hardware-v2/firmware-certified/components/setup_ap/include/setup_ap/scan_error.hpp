// uses-cert: stamp-file GOLD 6A8D-825A-E335-FBE8
/// @file
/// Why a scan of the networks nearby gave no records.
#pragma once

#include <cstdint>

namespace setup_ap {

/// Failures of a scan.
enum class ScanError : std::uint8_t {
    /// The radio is taken, as while the station is joining.
    Busy,
    /// The driver could not scan.
    Radio,
    /// The scan did not end in its time and was given up.
    Timeout
};

}  // namespace setup_ap
