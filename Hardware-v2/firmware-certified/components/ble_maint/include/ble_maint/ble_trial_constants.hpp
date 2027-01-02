// uses-cert: stamp-file GOLD 92BE-4528-1EDC-4D6C
/// @file
/// Values of the BLE switch of the trial image (DIGIRADIO_TRIAL_BLE): its
/// route, its names and how long "off" lasts. Never in a release.
#pragma once

#include <cstddef>

#include "ble_maint/ble_constants.hpp"
#include "core/quantity.hpp"

namespace ble_maint {

/// Path of the route that reads and sets the switch.
constexpr char kBleTrialPath[] = "/api/trial/ble-maint";

/// Names of the modes, in the order of BleTrialMode.
constexpr char kBleTrialNormalName[] = "normal";
constexpr char kBleTrialOffName[] = "off";
constexpr char kBleTrialOnName[] = "on";

/// Members of the body of the route.
constexpr char kBleTrialModeField[] = "mode";
constexpr char kBleTrialPasswordField[] = "password";

/// Whether the real store holds a password. Never the password itself.
constexpr char kBleTrialPasswordPresent[] = "present";
constexpr char kBleTrialPasswordAbsent[] = "absent";

/// Error code of a body that gives no known mode.
constexpr char kBleTrialBadMode[] = "bad_mode";

/// Error code of On when the record of the random password cannot be built.
constexpr char kBleTrialRecordFailed[] = "record_failed";

/// How long "off" lasts before the switch is back to "normal" by itself
/// (30 minutes), so that the board is never long without its emergency
/// access (condition 1 of the Architect).
constexpr core::Delay<core::ms> kBleTrialOffLimit{1800000};

/// Characters of the random password of "on" without a stored password.
constexpr char kBleTrialAlphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

/// Length of that password: the longest one the link accepts.
constexpr std::size_t kBleTrialPasswordBytes = kMaxPasswordBytes;

}  // namespace ble_maint
