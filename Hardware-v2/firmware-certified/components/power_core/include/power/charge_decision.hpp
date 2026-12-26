// uses-cert: stamp-file GOLD 55BC-349F-8EBA-FB4C
/// @file
/// What the charge keeper decided at its last round, and why.
#pragma once

#include <cstdint>
#include <optional>

#include "core/id.hpp"
#include "core/quantity.hpp"
#include "power/charge_temperature.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// Why the charge is held off; the first reason that holds, in this order.
enum class ChargeHoldReason : std::uint8_t {
    /// Nothing holds it: the charge is wanted.
    None,
    /// The start-up did not identify a BQ25896 at the charger's address.
    NotIdentified,
    /// The start-up of the charger failed.
    UnsafeSession,
    /// No battery is declared.
    NotFitted,
    /// A fault is present, or the faults could not be read.
    Fault,
    /// The fault cleared less than kFaultCooling ago.
    FaultCooling,
    /// The die temperature of the ESP32 is out of the charge window.
    Temperature,
    /// The cell reached kChargeStopCharge and is not yet back below
    /// kChargeResumeCharge.
    Full,
    /// The gauge never answered since the boot, so nothing watches the
    /// charge of the cell (batteria-senza-misuratore.md).
    Unmanaged,
};

/// Family of the counts of new start-ups of the charger.
// uses-cert: stamp GOLD 5642-15C5-673A-F0B7
struct ReapplyTag {
    /// Width of the count.
    using Rep = std::uint32_t;
};

/// Times the safe configuration was written again since the start: after
/// the chip lost it, or after a failed start-up.
using ReapplyCount = core::Id<ReapplyTag>;

/// What is known of CHG_CONFIG after the round.
enum class ChargeState : std::uint8_t {
    /// It was set off, or found off.
    Off,
    /// It was set on, or found on.
    On,
    /// It could not be set or read back; also before the first round.
    Unknown,
};

/// The outcome of one round of the keeper. By default, before the first
/// round, nothing is known of the charge.
// uses-cert: stamp GOLD 882D-B4F1-22B7-7D2C
struct ChargeDecision {
    /// CHG_CONFIG after the round.
    ChargeState state{ChargeState::Unknown};
    /// Why the charge is held off; None when it is wanted.
    ChargeHoldReason reason{ChargeHoldReason::None};
    /// The declaration the round acted on.
    BatteryFitted battery{BatteryFitted::No};
    /// New start-ups of the charger so far.
    ReapplyCount reapplied{0};
    /// The die temperature the round followed.
    DieNote temperature{};
    /// The charge voltage limit the charger held; nothing when unread.
    std::optional<core::Voltage<core::mV>> chargeLimit{};
};

}  // namespace power
