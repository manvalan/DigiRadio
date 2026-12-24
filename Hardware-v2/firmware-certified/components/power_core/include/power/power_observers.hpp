// uses-cert: stamp-file GOLD 2750-51B4-56EC-CFBF
/// @file
/// Ports told about every real reading of the charger and of the gauge.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"
#include "power/battery_state.hpp"
#include "power/charge_decision.hpp"
#include "power/charger_status.hpp"
#include "power/full_charge.hpp"
#include "power/max17048.hpp"
#include "power/power_status.hpp"

namespace power {

/// Is told what each real reading of the charger gave.
// uses-cert: stamp GOLD B55F-FB61-2A06-B15F
class IChargerObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IChargerObserver() = default;

    /// The status or the error, read at the given uptime.
    virtual void onStatus(
        const platform::PlatformResult<ChargerStatus>& status,
        std::uint32_t nowMs) = 0;
};

/// Is told what each real reading of the gauge gave.
// uses-cert: stamp GOLD 1F14-E8A0-9CA9-FA19
class IGaugeObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IGaugeObserver() = default;

    /// The reading or the error, read at the given uptime.
    virtual void onReading(
        const platform::PlatformResult<GaugeReading>& reading,
        std::uint32_t nowMs) = 0;
};

/// Is told the whole status after each round of real readings.
// uses-cert: stamp GOLD 899C-4348-E49B-A469
class IPowerStatusObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IPowerStatusObserver() = default;

    /// The status as the round left it, and what the keeper decided about
    /// the charge in it.
    virtual void onRound(
        const PowerStatus& status, const ChargeDecision& charge) = 0;
};

/// Is told the state of the low battery at each tick of the power side.
// uses-cert: stamp GOLD 5CDA-C262-68C8-5289
class IBatteryObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IBatteryObserver() = default;

    /// The state as the latest round left it.
    virtual void onBattery(BatteryState state) = 0;
};

/// Is told the recorded full charge at each tick of the power side.
// uses-cert: stamp GOLD DEDF-AD57-73EB-7E44
class IFullChargeObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IFullChargeObserver() = default;

    /// The full charge in force; nothing while none is recorded.
    virtual void onFullCharge(const std::optional<FullCharge>& full) = 0;
};

/// Who is told; a null member is nobody. All must outlive the monitor.
// uses-cert: stamp GOLD 1E31-74A7-50B6-3C06
struct PowerObservers {
    /// Told the charger readings.
    IChargerObserver* charger = nullptr;
    /// Told the gauge readings.
    IGaugeObserver* gauge = nullptr;
    /// Told the status of each round.
    IPowerStatusObserver* status = nullptr;
    /// Told the state of the battery, by the power side.
    IBatteryObserver* battery = nullptr;
    /// Told the recorded full charge, by the power side.
    IFullChargeObserver* full = nullptr;
};

}  // namespace power
