// uses-cert: stamp-file GOLD DB6D-9710-CB02-5762
/// @file
/// The faults of one answer of REG0C of the BQ25896, by name (p.45).
#pragma once

#include <cstdint>
#include <optional>

#include "power/bq25896_registers.hpp"

namespace power {

/// Whether one fault is in an answer of REG0C.
enum class FaultState : std::uint8_t {
    /// Its bits are zero.
    Clear,
    /// At least one of its bits is set.
    Raised,
};

/// CHRG_FAULT of REG0C; the order is the code of the chip.
enum class ChargeFault : std::uint8_t {
    /// No charge fault.
    None,
    /// The input is out of range.
    Input,
    /// The chip shut down because it was too hot.
    Thermal,
    /// The charge safety timer expired.
    SafetyTimer,
};

/// TS zone as NTC_FAULT of REG0C names it (p.45).
enum class ThermistorZone : std::uint8_t {
    /// No temperature fault.
    Normal,
    /// TS warm.
    Warm,
    /// TS cool.
    Cool,
    /// TS cold.
    Cold,
    /// TS hot.
    Hot,
};

/// One answer of REG0C. By default it holds no fault.
// uses-cert: stamp GOLD 4657-2D0B-A687-0C6A
class FaultSet {
public:
    /// No fault.
    constexpr FaultSet() noexcept = default;

    /// The faults of the byte read from REG0C.
    // uses-cert: stamp GOLD 1192-EDB7-3B23-07E3
    constexpr explicit FaultSet(ChargerByte raw) noexcept : raw_{raw} {}

    /// Whether the I2C watchdog expired.
    // uses-cert: stamp GOLD E419-E1DA-BD6D-2DF4
    [[nodiscard]] constexpr FaultState watchdog() const noexcept
    {
        return stateOf(kWatchdogFaultBit);
    }

    /// Whether the boost converter failed.
    // uses-cert: stamp GOLD AC86-DFF0-37DD-910B
    [[nodiscard]] constexpr FaultState boost() const noexcept
    {
        return stateOf(kBoostFaultBit);
    }

    /// Why the charge stopped, if a fault stopped it.
    // uses-cert: stamp GOLD 55F7-39CB-E77F-91ED
    [[nodiscard]] constexpr ChargeFault charge() const noexcept
    {
        return static_cast<ChargeFault>(
            (raw_.value() & kChargeFaultMask.value()) >> kChargeFaultShift);
    }

    /// Whether the battery is over voltage.
    // uses-cert: stamp GOLD 2B4A-F354-E6E9-64D3
    [[nodiscard]] constexpr FaultState battery() const noexcept
    {
        return stateOf(kBatteryFaultBit);
    }

    /// Whether the thermistor reports a temperature fault.
    // uses-cert: stamp GOLD 89EF-4FDD-5292-C02E
    [[nodiscard]] constexpr FaultState thermistor() const noexcept
    {
        return stateOf(kNtcFaultMask);
    }

    /// The TS zone; nothing for a code the datasheet does not define.
    // uses-cert: stamp GOLD F3D3-8EF6-D746-9281
    [[nodiscard]] constexpr std::optional<ThermistorZone> zone()
        const noexcept
    {
        switch (raw_.value() & kNtcFaultMask.value()) {
        case kNtcNormalCode:
            return ThermistorZone::Normal;
        case kNtcWarmCode:
            return ThermistorZone::Warm;
        case kNtcCoolCode:
            return ThermistorZone::Cool;
        case kNtcColdCode:
            return ThermistorZone::Cold;
        case kNtcHotCode:
            return ThermistorZone::Hot;
        default:
            return std::nullopt;
        }
    }

    /// The byte as the chip answered it.
    // uses-cert: stamp GOLD 5E91-CAC6-86CD-3B40
    [[nodiscard]] constexpr ChargerByte raw() const noexcept { return raw_; }

private:
    /// Raised when a bit of the mask is set.
    // uses-cert: stamp GOLD 3050-7FB3-DFF6-769F
    [[nodiscard]] constexpr FaultState stateOf(
        ChargerByte mask) const noexcept
    {
        return (raw_.value() & mask.value()) != 0 ? FaultState::Raised
                                                  : FaultState::Clear;
    }

    ChargerByte raw_{0};
};

}  // namespace power
