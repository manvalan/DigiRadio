// uses-cert: stamp-file GOLD BFE9-1C4B-3171-3C49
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
};

/// State of the analog domain and the last refusal.
// uses-cert: stamp GOLD C68C-3A51-E7C0-123F
struct AnalogStatus {
    /// Power of the domain now.
    AnalogState state;
    /// Why the last power-on command was refused.
    Refusal lastRefusal;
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
    static_cast<const char*>(kRefusalPinText)};

/// Name of the state, as health reports it.
// uses-cert: stamp GOLD B471-BE68-93D4-DC7C
[[nodiscard]] constexpr const char* textOf(AnalogState state) noexcept
{
    return kAnalogStateTexts[static_cast<std::size_t>(state)];
}

/// Name of the refusal, as health reports it.
// uses-cert: stamp GOLD CEE2-B0EF-9D63-1B86
[[nodiscard]] constexpr const char* textOf(Refusal refusal) noexcept
{
    return kRefusalTexts[static_cast<std::size_t>(refusal)];
}

}  // namespace power
