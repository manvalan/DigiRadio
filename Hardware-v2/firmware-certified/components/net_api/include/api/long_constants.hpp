// uses-cert: stamp-file GOLD C24B-F810-C55B-BD66
/// @file
/// Longest time of each long operation of the API. The endpoint gives its
/// deadline to the port, which answers PortFailure::Timeout past it. The
/// values are proposals, to be confirmed by measures on the board.
#pragma once

#include "core/quantity.hpp"

namespace api {

/// Scan of the Wi-Fi networks.
constexpr core::Delay<core::ms> kWifiScanDeadline{10000};

/// Automatic search of one station.
constexpr core::Delay<core::ms> kStationScanDeadline{85000};

/// Scan of the whole FM band.
constexpr core::Delay<core::ms> kBandScanDeadline{110000};

/// Connection to a Bluetooth speaker.
constexpr core::Delay<core::ms> kBtConnectDeadline{14000};

/// Seek of the tuner.
constexpr core::Delay<core::ms> kSeekDeadline{14000};

/// Measure of the crystal offset.
constexpr core::Delay<core::ms> kXtalMeasureDeadline{30000};

/// Calibration of the crystal.
constexpr core::Delay<core::ms> kXtalCalibrateDeadline{10000};

}  // namespace api
