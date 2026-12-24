// uses-cert: stamp-file GOLD EE22-C8E5-8C35-BB04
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

/// Switching the Bluetooth module on or off: over the 25 s the module may
/// take to be ready, under the 30 s the app waits to switch it off.
constexpr core::Delay<core::ms> kBtPowerDeadline{28000};

/// Time a Bluetooth scan is given beyond the seconds it listens.
constexpr core::Delay<core::ms> kBtScanMargin{5000};

/// Connection to a Bluetooth speaker: under the 90 s the app waits.
/// Approved by the Architect on 22/12 at 22:40 UTC.
constexpr core::Delay<core::ms> kBtConnectDeadline{85000};

/// Seek of the tuner.
constexpr core::Delay<core::ms> kSeekDeadline{14000};

/// Measure of the crystal offset.
constexpr core::Delay<core::ms> kXtalMeasureDeadline{30000};

/// Calibration of the crystal.
constexpr core::Delay<core::ms> kXtalCalibrateDeadline{10000};

}  // namespace api
