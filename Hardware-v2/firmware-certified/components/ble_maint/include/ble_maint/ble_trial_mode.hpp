// uses-cert: stamp-file GOLD 13C1-8C2F-3308-D745
/// @file
/// The modes of the BLE switch of the trial image, and their names.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

namespace ble_maint {

/// What the trial switch does to the maintenance BLE. Normal: as in the
/// release. Off: the BLE service sees no password and closes the stack.
/// On: it sees a password, a random one when none is stored, and opens it.
enum class BleTrialMode : std::uint8_t { Normal, Off, On };

/// Why a text is not a mode.
enum class TrialModeError : std::uint8_t {
    /// Not one of "normal", "off", "on".
    Unknown,
};

/// The mode named by the text.
[[nodiscard]] std::expected<BleTrialMode, TrialModeError> parseBleTrialMode(
    std::string_view text) noexcept;

/// The name of the mode.
[[nodiscard]] std::string_view bleTrialModeName(BleTrialMode mode) noexcept;

}  // namespace ble_maint
