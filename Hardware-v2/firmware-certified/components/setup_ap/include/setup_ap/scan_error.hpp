// uses-cert: stamp-file GOLD D434-A95C-387E-5AAE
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
    Radio
};

}  // namespace setup_ap
