// uses-cert: stamp-file GOLD 8CB4-3A0A-6A5C-581F
/// @file
/// Limits, member names and letters of the compact BLE status.
#pragma once

#include <cstddef>
#include <cstdint>

namespace ble_maint {

/// Largest compact status, in bytes. protocomm_nimble carries 512 bytes and
/// sec2 adds 16 of them, so this leaves a margin.
constexpr std::size_t kBleStatusMaxBytes = 400;

/// Longest firmware text in the status; a longer one is cut to this length
/// and ends with the truncation mark.
constexpr std::size_t kBleStatusFirmwareChars = 24;

/// Last character of a firmware text that was cut.
constexpr char kBleStatusTruncationMark = '~';

/// Stands for a character that JSON would need to escape or that is not
/// printable ASCII, so that no text grows when it is written.
constexpr char kBleStatusReplacedChar = '?';

/// Base of the numbers in the JSON, to compute their longest length.
constexpr std::uint32_t kBleStatusDecimalBase = 10;

/// Name of a value outside its enumeration.
constexpr char kBleStatusUnknownName[] = "unknown";

/// Wi-Fi value while the station holds a connection.
constexpr char kBleStatusWifiOn[] = "on";

/// Wi-Fi value while the station holds no connection.
constexpr char kBleStatusWifiOff[] = "off";

/// Member with the short firmware text.
constexpr char kBleStatusFirmwareKey[] = "fw";

/// Member with the seconds since boot.
constexpr char kBleStatusUptimeKey[] = "up";

/// Member with the index of the running slot.
constexpr char kBleStatusSlotKey[] = "slot";

/// Member that tells whether the running image is confirmed.
constexpr char kBleStatusConfirmedKey[] = "conf";

/// Member with the cause of the last reset.
constexpr char kBleStatusResetKey[] = "rst";

/// Member with the Wi-Fi state.
constexpr char kBleStatusWifiKey[] = "wifi";

/// Member with the signal of the joined node in dBm, or null.
constexpr char kBleStatusRssiKey[] = "rssi";

/// Member with the state of the maintenance BLE.
constexpr char kBleStatusBleKey[] = "ble";

/// Member with the state of the network stack. With the stack down there is
/// no HTTP card, so this one tells it.
constexpr char kBleStatusStackKey[] = "stack";

/// Member with the failed starts of the network stack in this boot.
constexpr char kBleStatusStackAttemptsKey[] = "stack_attempts";

/// Member with the letter of the analog subsystem.
constexpr char kBleStatusAnalogKey[] = "a";

/// Member with the letter of the DSP.
constexpr char kBleStatusDspKey[] = "d";

/// Member with the letter of the radio receiver.
constexpr char kBleStatusRadioKey[] = "r";

/// Member with the letter of the Bluetooth module.
constexpr char kBleStatusBtKey[] = "b";

/// Member with the letter of the battery charger.
constexpr char kBleStatusChargeKey[] = "c";

/// Member that tells a return to the safe image that was not possible;
/// absent otherwise.
constexpr char kBleStatusRecoveryKey[] = "rec";

/// Recovery value after a failed return to the safe image.
constexpr char kBleStatusRecoveryFailed[] = "failed";

/// Recovery value while the board is in minimal mode.
constexpr char kBleStatusRecoveryMinimal[] = "minimal";

/// Recovery value while the stack is down with no safe image to leave for.
constexpr char kBleStatusRecoveryMissing[] = "safe_missing";

/// Letter of a subsystem that this build does not report.
constexpr char kBleStatusLetterAbsent[] = "-";

/// Letter of a subsystem whose check has not run.
constexpr char kBleStatusLetterNotRun[] = "N";

/// Letter of a subsystem whose check passed.
constexpr char kBleStatusLetterPassed[] = "P";

/// Letter of a subsystem whose check failed.
constexpr char kBleStatusLetterFailed[] = "F";

}  // namespace ble_maint
