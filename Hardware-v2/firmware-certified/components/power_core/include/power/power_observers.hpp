// uses-cert: stamp-file GOLD 8D3D-8964-3589-C48A
/// @file
/// Ports told about every real reading of the charger and of the gauge.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"
#include "power/charger_status.hpp"
#include "power/max17048.hpp"
#include "power/power_status.hpp"

namespace power {

/// Is told what each real reading of the charger gave.
// uses-cert: stamp GOLD 10B7-2F1D-DF48-2123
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
// uses-cert: stamp GOLD BA9A-5EA1-6301-5A6F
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
// uses-cert: stamp GOLD 4048-232D-691F-B1A5
class IPowerStatusObserver {
public:
    /// Lets the concrete observer release its resources.
    virtual ~IPowerStatusObserver() = default;

    /// The status as the round left it.
    virtual void onRound(const PowerStatus& status) = 0;
};

/// Who is told; a null member is nobody. All must outlive the monitor.
// uses-cert: stamp GOLD 1378-1923-1943-164C
struct PowerObservers {
    /// Told the charger readings.
    IChargerObserver* charger = nullptr;
    /// Told the gauge readings.
    IGaugeObserver* gauge = nullptr;
    /// Told the status of each round.
    IPowerStatusObserver* status = nullptr;
};

}  // namespace power
