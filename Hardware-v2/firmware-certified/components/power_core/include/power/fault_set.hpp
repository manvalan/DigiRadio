// uses-cert: stamp-file GOLD 59F4-580A-DDFD-4669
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
// uses-cert: stamp GOLD 9B13-198A-CFE8-720C
class FaultSet {
public:
    /// No fault.
    constexpr FaultSet() noexcept = default;

    /// The faults of the byte read from REG0C.
    // uses-cert: stamp GOLD 7924-3C0D-CBDA-E46F
    constexpr explicit FaultSet(ChargerByte raw) noexcept : raw_{raw} {}

    /// Whether the I2C watchdog expired.
    // uses-cert: stamp GOLD 3A0F-22DE-0CD7-3925
    [[nodiscard]] constexpr FaultState watchdog() const noexcept
    {
        return stateOf(kWatchdogFaultBit);
    }

    /// Whether the boost converter failed.
    // uses-cert: stamp GOLD 271B-F5C8-FA28-D76D
    [[nodiscard]] constexpr FaultState boost() const noexcept
    {
        return stateOf(kBoostFaultBit);
    }

    /// Why the charge stopped, if a fault stopped it.
    // uses-cert: stamp GOLD 2755-3A83-040B-C743
    [[nodiscard]] constexpr ChargeFault charge() const noexcept
    {
        return static_cast<ChargeFault>(
            (raw_.value() & kChargeFaultMask.value()) >> kChargeFaultShift);
    }

    /// Whether the battery is over voltage.
    // uses-cert: stamp GOLD 5836-8D18-10B8-864B
    [[nodiscard]] constexpr FaultState battery() const noexcept
    {
        return stateOf(kBatteryFaultBit);
    }

    /// Whether the thermistor reports a temperature fault.
    // uses-cert: stamp GOLD 301A-1689-59DE-0D1A
    [[nodiscard]] constexpr FaultState thermistor() const noexcept
    {
        return stateOf(kNtcFaultMask);
    }

    /// The TS zone; nothing for a code the datasheet does not define.
    // uses-cert: stamp GOLD 34AA-8C3C-C800-72E2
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
    // uses-cert: stamp GOLD 8C4D-18A2-8FB9-E170
    [[nodiscard]] constexpr ChargerByte raw() const noexcept { return raw_; }

private:
    /// Raised when a bit of the mask is set.
    // uses-cert: stamp GOLD 344E-DF35-6C3B-7EEA
    [[nodiscard]] constexpr FaultState stateOf(
        ChargerByte mask) const noexcept
    {
        return (raw_.value() & mask.value()) != 0 ? FaultState::Raised
                                                  : FaultState::Clear;
    }

    ChargerByte raw_{0};
};

}  // namespace power
