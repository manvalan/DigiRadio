// uses-cert: stamp-file GOLD 565A-BBC8-F727-2507
/// @file
/// What the analog domain control reports, and its names for health.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace power {

/// Power of the analog domain.
enum class AnalogState : std::uint8_t {
    /// Not powered.
    Off,
    /// Powered, not yet settled.
    Settling,
    /// Powered and settled.
    On,
};

/// Why the last power-on command was refused.
enum class Refusal : std::uint8_t {
    /// No refusal since the last accepted power-on.
    None,
    /// The start-up could not make the charging safe.
    ChargeNotSafe,
    /// An OTA was in progress.
    Ota,
    /// The enable line could not be driven.
    PinError,
    /// The boot preset was already used, or a person switched off.
    PresetSpent,
    /// The battery is critical and there is no input.
    BatteryCritical,
    /// The board is about to reboot.
    RestartPending,
};

/// Who asked for the last power-on.
enum class PowerOrigin : std::uint8_t {
    /// Never powered on since boot.
    None,
    /// A person's command.
    Command,
    /// The stored preference, after the boot.
    UserPreset,
    /// An alarm under the stored preference.
    Alarm,
};

/// Whether the person asked for the domain to power on by itself after boot.
enum class AutoPreference : std::uint8_t {
    /// Only a command powers the domain on. The default.
    Off,
    /// It may also power on after the boot, and for alarms.
    On,
};

/// What health reports about the analog domain.
// uses-cert: stamp GOLD D490-0F04-360B-1474
struct AnalogStatus {
    /// Power of the domain now.
    AnalogState state;
    /// Why the last power-on command was refused.
    Refusal lastRefusal;
    /// Who asked for the last off-to-on transition.
    PowerOrigin lastOrigin;
    /// The stored automatic power-on preference.
    AutoPreference autoPreference;
};

/// Name of AnalogState::Off.
constexpr char kAnalogOffText[] = "off";
/// Name of AnalogState::Settling.
constexpr char kAnalogSettlingText[] = "settling";
/// Name of AnalogState::On.
constexpr char kAnalogOnText[] = "on";
/// Name of Refusal::None.
constexpr char kRefusalNoneText[] = "none";
/// Name of Refusal::ChargeNotSafe.
constexpr char kRefusalChargeText[] = "charge_not_safe";
/// Name of Refusal::Ota.
constexpr char kRefusalOtaText[] = "ota";
/// Name of Refusal::PinError.
constexpr char kRefusalPinText[] = "pin_error";
/// Name of Refusal::PresetSpent.
constexpr char kRefusalPresetText[] = "preset_spent";
/// Name of Refusal::BatteryCritical.
constexpr char kRefusalBatteryText[] = "battery_critical";
/// Name of Refusal::RestartPending.
constexpr char kRefusalRestartText[] = "restart_pending";

/// Name of PowerOrigin::None.
constexpr char kOriginNoneText[] = "none";
/// Name of PowerOrigin::Command.
constexpr char kOriginCommandText[] = "command";
/// Name of PowerOrigin::UserPreset.
constexpr char kOriginPresetText[] = "user_preset";
/// Name of PowerOrigin::Alarm.
constexpr char kOriginAlarmText[] = "alarm";
/// Name of AutoPreference::Off.
constexpr char kAutoOffText[] = "off";
/// Name of AutoPreference::On.
constexpr char kAutoOnText[] = "on";

/// Names of the origins, in PowerOrigin order.
constexpr std::array kPowerOriginTexts{
    static_cast<const char*>(kOriginNoneText),
    static_cast<const char*>(kOriginCommandText),
    static_cast<const char*>(kOriginPresetText),
    static_cast<const char*>(kOriginAlarmText)};

/// Names of the preference values, in AutoPreference order.
constexpr std::array kAutoPreferenceTexts{
    static_cast<const char*>(kAutoOffText),
    static_cast<const char*>(kAutoOnText)};

/// Names of the states, in AnalogState order.
constexpr std::array kAnalogStateTexts{
    static_cast<const char*>(kAnalogOffText),
    static_cast<const char*>(kAnalogSettlingText),
    static_cast<const char*>(kAnalogOnText)};

/// Names of the refusals, in Refusal order.
constexpr std::array kRefusalTexts{
    static_cast<const char*>(kRefusalNoneText),
    static_cast<const char*>(kRefusalChargeText),
    static_cast<const char*>(kRefusalOtaText),
    static_cast<const char*>(kRefusalPinText),
    static_cast<const char*>(kRefusalPresetText),
    static_cast<const char*>(kRefusalBatteryText),
    static_cast<const char*>(kRefusalRestartText)};

/// Name of the state, as health reports it.
// uses-cert: stamp GOLD 51F6-F560-2284-2D91
[[nodiscard]] constexpr const char* textOf(AnalogState state) noexcept
{
    return kAnalogStateTexts[static_cast<std::size_t>(state)];
}

/// Name of the refusal, as health reports it.
// uses-cert: stamp GOLD BE73-6461-A4C6-5113
[[nodiscard]] constexpr const char* textOf(Refusal refusal) noexcept
{
    return kRefusalTexts[static_cast<std::size_t>(refusal)];
}

/// Name of the origin, as health reports it.
// uses-cert: stamp GOLD 858E-1A73-96A3-C2A0
[[nodiscard]] constexpr const char* textOf(PowerOrigin origin) noexcept
{
    return kPowerOriginTexts[static_cast<std::size_t>(origin)];
}

/// Name of the preference, as health reports it.
// uses-cert: stamp GOLD 4813-8667-1443-EBA7
[[nodiscard]] constexpr const char* textOf(AutoPreference preference) noexcept
{
    return kAutoPreferenceTexts[static_cast<std::size_t>(preference)];
}

}  // namespace power
